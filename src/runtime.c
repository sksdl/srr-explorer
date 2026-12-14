#include "internal.h"

/* Cooperative scheduler: one declared C segment runs between IPC boundaries. */
Thread th[NT];
Request req[NR];
Pulse pulses[NR];
Name names[NC];
int channels[NC], connections[NC], nnames, nthreads, running = -1, sequence,
                                                     step, nevents, nchoices;
Event events[NE];
Choice choices[NS];
int checks, failed_checks;
const char *finding = "ok", *reason = "all declared threads completed";
int stopping, steps_limit = 60;
pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
_Thread_local int tid = -1;

void issue(const char *f, const char *r) {
  if (!strcmp(finding, "ok")) {
    finding = f;
    reason = r;
  }
}
void record(const char *op, int rcvid, int value, const char *detail) {
  if (nevents == NE) {
    issue("bound", "event limit reached");
    return;
  }
  Event *e = &events[nevents++];
  e->step = step;
  e->tid = tid;
  e->op = op;
  e->rcvid = rcvid;
  e->value = value;
  e->detail = detail;
  e->line = tid < 0 ? 0 : th[tid].line;
  e->file = tid < 0 ? "setup" : th[tid].file;
  for (int i = 0; i < nthreads; i++)
    e->state[i] = th[i].state;
}
static void wait_turn(void) {
  while (!th[tid].permit && !stopping)
    pthread_cond_wait(&cv, &mu);
  if (stopping) {
    pthread_mutex_unlock(&mu);
    pthread_exit(NULL);
  }
  th[tid].permit = 0;
}
/* gate ends the previous C segment and pauses before the next atomic operation.
 */
void gate(const char *op, const char *file, int line) {
  if (tid < 0)
    return;
  pthread_mutex_lock(&mu);
  th[tid].op = op;
  th[tid].file = file;
  th[tid].line = line;
  th[tid].state = READY;
  th[tid].registered = 1;
  running = -1;
  pthread_cond_broadcast(&cv);
  wait_turn();
}
void leave(void) {
  if (tid >= 0)
    pthread_mutex_unlock(&mu);
}
void block(int state) {
  th[tid].state = state;
  running = -1;
  pthread_cond_broadcast(&cv);
  while (th[tid].state != READY && !stopping)
    pthread_cond_wait(&cv, &mu);
  wait_turn();
  record("RETURN", th[tid].request, th[tid].result, "blocked call resumes");
}
void *srr_thread_return(const char *file, int line) {
  if (tid >= 0) {
    th[tid].exit_file = file;
    th[tid].exit_line = line;
  }
  return NULL;
}
static void *worker(void *arg) {
  tid = (int)(long)arg;
  gate("START", "harness", 0);
  record("START", 0, 0, "declared thread begins");
  leave();
  th[tid].def.entry(th[tid].def.arg);
  gate("EXIT", th[tid].exit_file ? th[tid].exit_file : th[tid].file,
       th[tid].exit_file ? th[tid].exit_line : th[tid].line);
  th[tid].state = DONE;
  record("EXIT", 0, 0, "declared thread returns");
  running = -1;
  pthread_cond_broadcast(&cv);
  pthread_mutex_unlock(&mu);
  return NULL;
}
int srr_run(const srr_thread *defs, int n) {
  if (n < 1 || n > NT) {
    issue("unsupported", "declare one to three threads");
    output();
    return 2;
  }
  for (int i = 0; i < n; i++)
    if (defs[i].priority < 1 || defs[i].priority > 255) {
      issue("unsupported", "declared priority must be between 1 and 255");
      output();
      return 2;
    }
  nthreads = n;
  pthread_t workers[NT];
  int prefix[NS], np = 0;
  const char *s = getenv("SRR_PREFIX");
  if (s) {
    char *copy = strdup(s), *token = strtok(copy, ",");
    while (token && np < NS) {
      prefix[np++] = atoi(token);
      token = strtok(NULL, ",");
    }
    free(copy);
  }
  if (getenv("SRR_MAX_STEPS"))
    steps_limit = atoi(getenv("SRR_MAX_STEPS"));
  if (steps_limit < 1 || steps_limit > NS)
    steps_limit = 60;
  pthread_mutex_lock(&mu);
  for (int i = 0; i < n; i++) {
    th[i].def = defs[i];
    th[i].state = READY;
    pthread_create(&workers[i], NULL, worker, (void *)(long)i);
  }
  for (;;) {
    int ready = 0;
    for (int i = 0; i < n; i++)
      ready += th[i].registered;
    if (ready == n)
      break;
    pthread_cond_wait(&cv, &mu);
  }
  for (step = 1; step <= steps_limit; step++) {
    if (strcmp(finding, "ok"))
      break;
    Choice choice = {0};
    for (int i = 0; i < n; i++)
      if (th[i].state == READY)
        choice.ready[choice.n++] = i;
    if (!choice.n) {
      int done = 0;
      for (int i = 0; i < n; i++)
        done += th[i].state == DONE;
      if (done == n)
        break;
      int open = 0, deferred = 0, abandoned = 0;
      for (int r = 1; r < NR; r++)
        if (req[r].used && req[r].receiver >= 0 && !req[r].closed) {
          open++;
          deferred += req[r].deferred;
          abandoned += th[req[r].receiver].state == DONE && !req[r].deferred;
        }
      if (abandoned)
        issue("missing_reply",
              "receiver exited with an undelegated reply debt");
      else if (has_cycle())
        issue("send_cycle", "wait-for graph contains a cycle");
      else if (open && deferred == open)
        issue("unresolved", "delegated reply is still pending at quiescence");
      else
        issue("stalled", "no runnable declared thread; inspect incomplete "
                         "harness or missing receive");
      break;
    }
    int selected = step <= np ? prefix[step - 1] : choice.ready[0], valid = 0;
    for (int i = 0; i < choice.n; i++)
      valid |= selected == choice.ready[i];
    if (!valid) {
      issue("invalid_replay", "saved choice is no longer runnable");
      break;
    }
    choice.selected = selected;
    choices[nchoices++] = choice;
    running = selected;
    th[selected].permit = 1;
    pthread_cond_broadcast(&cv);
    struct timespec until;
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_sec += 2;
    while (running >= 0) {
      if (pthread_cond_timedwait(&cv, &mu, &until) == ETIMEDOUT) {
        issue("unsupported",
              "C segment did not reach an IPC boundary within two seconds");
        break;
      }
    }
  }
  if (step > steps_limit) {
    int done = 0;
    for (int i = 0; i < n; i++)
      done += th[i].state == DONE;
    if (done != n)
      issue("bound", "IPC choice limit reached");
  }
  stopping = 1;
  pthread_cond_broadcast(&cv);
  pthread_mutex_unlock(&mu);
  output();
  fflush(NULL);
  /* Each explored execution is a fresh process. A stuck C segment cannot block
   * cleanup. */
  _Exit(!strcmp(finding, "ok") ? 0
        : (!strcmp(finding, "missing_reply") ||
           !strcmp(finding, "send_cycle") || !strcmp(finding, "pulse_reply"))
            ? 1
            : 2);
}
