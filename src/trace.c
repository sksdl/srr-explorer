#include "internal.h"
const char *states[] = {"READY", "SEND-blocked", "RECEIVE-blocked",
                        "REPLY-blocked", "DONE"};

/* JSON ledger and wait-for graph at global quiescence. */
static void quote(FILE *f, const char *s) {
  fputc('"', f);
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    if (*p == '"' || *p == '\\')
      fprintf(f, "\\%c", *p);
    else if (*p < 32)
      fprintf(f, "\\u%04x", *p);
    else
      fputc(*p, f);
  }
  fputc('"', f);
}
void output(void) {
  const char *path = getenv("SRR_TRACE");
  FILE *f = path ? fopen(path, "w") : stdout;
  if (!f)
    return;
  fprintf(f, "{\"schema\":1,\"finding\":");
  quote(f, finding);
  fprintf(f, ",\"reason\":");
  quote(f, reason);
  fprintf(f, ",\"checks\":%d,\"failed_checks\":%d,\"threads\":[", checks,
          failed_checks);
  for (int i = 0; i < nthreads; i++) {
    if (i)
      fputc(',', f);
    quote(f, th[i].def.name);
  }
  fprintf(f, "],\"choices\":[");
  for (int i = 0; i < nchoices; i++) {
    if (i)
      fputc(',', f);
    fprintf(f, "{\"selected\":%d,\"ready\":[", choices[i].selected);
    for (int j = 0; j < choices[i].n; j++)
      fprintf(f, "%s%d", j ? "," : "", choices[i].ready[j]);
    fprintf(f, "]}");
  }
  fprintf(f, "],\"events\":[");
  for (int i = 0; i < nevents; i++) {
    Event *e = &events[i];
    if (i)
      fputc(',', f);
    fprintf(f, "{\"step\":%d,\"thread\":%d,\"line\":%d,\"file\":", e->step,
            e->tid, e->line);
    quote(f, e->file);
    fprintf(f, ",\"op\":");
    quote(f, e->op);
    fprintf(f, ",\"rcvid\":%d,\"value\":%d,\"detail\":", e->rcvid, e->value);
    quote(f, e->detail);
    fprintf(f, ",\"states\":[");
    for (int j = 0; j < nthreads; j++) {
      if (j)
        fputc(',', f);
      quote(f, states[e->state[j]]);
    }
    fprintf(f, "]}");
  }
  fprintf(f, "],\"debt\":[");
  int comma = 0;
  for (int i = 1; i < NR; i++)
    if (req[i].used && req[i].receiver >= 0) {
      fprintf(f,
              "%s{\"rcvid\":%d,\"sender\":%d,\"receiver\":%d,\"closed\":%s,"
              "\"deferred\":%s}",
              comma++ ? "," : "", i, req[i].sender, req[i].receiver,
              req[i].closed ? "true" : "false",
              req[i].deferred ? "true" : "false");
    }
  fprintf(f, "]}\n");
  if (path)
    fclose(f);
}
int has_cycle(void) {
  int edge[NT];
  for (int i = 0; i < nthreads; i++) {
    edge[i] = -1;
    if (th[i].state == REPLY && th[i].request > 0) {
      Request *q = &req[th[i].request];
      if (th[q->receiver].state != DONE)
        edge[i] = q->receiver;
    }
    if (th[i].state == SEND) {
      int c = req[th[i].request].chid;
      if (channels[c] >= 2) {
        int receiver = channels[c] - 2;
        if (receiver >= nthreads) {
          issue("unsupported", "channel contract names an undeclared receiver");
          return 0;
        }
        edge[i] = receiver;
      }
    }
  }
  for (int i = 0; i < nthreads; i++) {
    int cur = i, seen = 0;
    while (cur >= 0) {
      if (seen & (1 << cur))
        return 1;
      seen |= 1 << cur;
      cur = edge[cur];
    }
  }
  return 0;
}
