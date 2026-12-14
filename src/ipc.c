#include "internal.h"

/* Local channels, queues, message delivery and response ownership. */
static int error(int e) {
  errno = e;
  return -1;
}
static int channel_ok(int c) { return c > 0 && c < NC && channels[c]; }
static int coid_chid(int c) { return c > 0 && c < NC ? connections[c] : 0; }
static int new_channel(void) {
  for (int i = 1; i < NC; i++)
    if (!channels[i])
      return channels[i] = tid + 2, i;
  issue("bound", "channel limit");
  return -1;
}
void srr_bind(int c, int receiver) {
  if (tid < 0 && channel_ok(c) && receiver >= 0 && receiver < NT)
    channels[c] = receiver + 2;
  else
    issue("unsupported", "invalid single-receiver channel contract");
}
static int new_connection(int chid) {
  for (int i = 1; i < NC; i++)
    if (!connections[i])
      return connections[i] = chid, i;
  issue("bound", "connection limit");
  return -1;
}
static void bytes(void *dst, size_t dn, const void *src, size_t sn) {
  if (dst && src && dn && sn)
    memcpy(dst, src, dn < sn ? dn : sn);
}
static void deliver(int r, int receiver) {
  Request *q = &req[r];
  Thread *t = &th[receiver];
  q->receiver = receiver;
  th[q->sender].state = REPLY;
  bytes(t->buf, t->size, q->sbuf, q->sn);
  t->result = r;
  t->request = r;
  t->error = 0;
  if (t->info) {
    memset(t->info, 0, sizeof(*t->info));
    t->info->pid = getpid();
    t->info->tid = q->sender + 1;
    t->info->chid = q->chid;
    t->info->coid = q->coid;
    t->info->scoid = q->coid;
    t->info->msglen = q->sn < t->size ? q->sn : t->size;
    t->info->srcmsglen = q->sn;
    t->info->dstmsglen = q->rn;
  }
  t->state = READY;
  record("RECEIVED", r, 0, "reply debt opens");
  Event *event = &events[nevents - 1];
  event->tid = receiver;
  event->file = t->file;
  event->line = t->line;
}
static void deliver_pulse(int p, int receiver) {
  Thread *t = &th[receiver];
  Pulse *q = &pulses[p];
  t->error = 0;
  t->request = 0;
  if (t->size < sizeof(struct _pulse)) {
    t->error = EFAULT;
    t->result = -1;
  } else {
    struct _pulse b = {0};
    b.code = q->code;
    b.value.sival_int = q->value;
    b.scoid = q->coid;
    memcpy(t->buf, &b, sizeof b);
    t->result = 0;
  }
  q->used = 0;
  t->state = READY;
  record("PULSE_RECEIVED", 0, t->result, "no reply debt");
  Event *event = &events[nevents - 1];
  event->tid = receiver;
  event->file = t->file;
  event->line = t->line;
}
static int waiting(int chid, int pulse) {
  for (int i = 0; i < nthreads; i++)
    if (th[i].state == RECEIVE && th[i].recv_chid == chid &&
        (!th[i].pulse_only || pulse))
      return i;
  return -1;
}

int srr_channel(int flags, const char *f, int l) {
  gate("ChannelCreate", f, l);
  int v;
  if (flags) {
    issue("unsupported", "channel flags are unsupported");
    v = error(ENOTSUP);
  } else
    v = new_channel();
  record("ChannelCreate", 0, v, "local channel");
  leave();
  return v;
}
int srr_connect(unsigned nd, int pid, int chid, unsigned index, int flags,
                const char *f, int l) {
  gate("ConnectAttach", f, l);
  int v;
  if (nd || (pid && pid != getpid()) || flags ||
      (index && index != _NTO_SIDE_CHANNEL)) {
    issue("unsupported", "remote pid, connection flags or file-descriptor "
                         "indices are unsupported");
    v = error(ENOTSUP);
  } else if (!channel_ok(chid))
    v = error(ESRCH);
  else
    v = new_connection(chid);
  record("ConnectAttach", 0, v, "local connection");
  leave();
  return v;
}
int srr_detach(int c, const char *f, int l) {
  gate("ConnectDetach", f, l);
  int v = 0;
  int active = 0;
  for (int r = 1; r < NR; r++)
    active |= req[r].used && !req[r].closed && req[r].coid == c;
  if (active) {
    issue("unsupported",
          "detaching a connection with an outstanding send is unsupported");
    v = error(ENOTSUP);
  } else if (!coid_chid(c))
    v = error(EBADF);
  else
    connections[c] = 0;
  record("ConnectDetach", 0, v, "connection closed");
  leave();
  return v;
}
long srr_send(int c, const void *s, size_t sn, void *r, size_t rn,
              const char *f, int l) {
  gate("MsgSend", f, l);
  int chid = coid_chid(c);
  if (!chid) {
    record("MsgSend", 0, -1, "bad connection");
    leave();
    return error(EBADF);
  }
  if (tid < 0) {
    issue("unsupported", "MsgSend must run in a declared thread");
    return error(ENOTSUP);
  }
  int id;
  for (id = 1; id < NR && req[id].used; id++)
    ;
  if (id == NR) {
    issue("bound", "request limit");
    leave();
    return error(EAGAIN);
  }
  req[id] = (Request){.used = 1,
                      .chid = chid,
                      .coid = c,
                      .sender = tid,
                      .receiver = -1,
                      .priority = th[tid].def.priority,
                      .sequence = ++sequence,
                      .sbuf = s,
                      .sn = sn,
                      .rbuf = r,
                      .rn = rn};
  th[tid].request = id;
  th[tid].result = 0;
  th[tid].error = 0;
  th[tid].state = SEND;
  record("MsgSend", id, 0, "sender waits for receive");
  int receiver = waiting(chid, 0);
  if (receiver >= 0)
    deliver(id, receiver);
  th[tid].op = "MsgSend return";
  block(th[tid].state);
  int v = th[tid].result, e = th[tid].error;
  leave();
  return e ? error(e) : v;
}
int srr_receive(int chid, void *buf, size_t n, struct _msg_info *info, int only,
                int reentrant, const char *f, int l) {
  gate(only ? "MsgReceivePulse" : (reentrant ? "MsgReceive_r" : "MsgReceive"),
       f, l);
  if (!channel_ok(chid)) {
    record("RECEIVE_ERROR", 0, -1, "unknown channel");
    leave();
    return reentrant ? -ESRCH : error(ESRCH);
  }
  if (tid < 0) {
    issue("unsupported", "receive must run in a declared thread");
    return error(ENOTSUP);
  }
  if (channels[chid] >= 2 && channels[chid] - 2 != tid) {
    issue("unsupported",
          "receive violates the declared single-receiver channel contract");
    leave();
    return reentrant ? -ENOTSUP : error(ENOTSUP);
  }
  Thread *t = &th[tid];
  t->buf = buf;
  t->size = n;
  t->info = info;
  t->recv_chid = chid;
  t->pulse_only = only;
  t->request = 0;
  int best_r = 0, best_p = -1, priority = -2147483647, seq = 2147483647;
  for (int i = 1; i < NR; i++)
    if (!only && req[i].used && !req[i].closed && req[i].receiver < 0 &&
        req[i].chid == chid)
      if (req[i].priority > priority ||
          (req[i].priority == priority && req[i].sequence < seq)) {
        best_r = i;
        best_p = -1;
        priority = req[i].priority;
        seq = req[i].sequence;
      }
  for (int i = 0; i < NR; i++)
    if (pulses[i].used && pulses[i].chid == chid)
      if (pulses[i].priority > priority ||
          (pulses[i].priority == priority && pulses[i].sequence < seq)) {
        best_r = 0;
        best_p = i;
        priority = pulses[i].priority;
        seq = pulses[i].sequence;
      }
  if (best_r)
    deliver(best_r, tid);
  else if (best_p >= 0)
    deliver_pulse(best_p, tid);
  else {
    t->op = only ? "MsgReceivePulse return" : "MsgReceive return";
    t->state = RECEIVE;
    record("WAIT_RECEIVE", 0, 0, "channel empty");
    block(RECEIVE);
  }
  int v = t->result, e = t->error;
  leave();
  return e ? (reentrant ? -e : error(e)) : v;
}
int srr_reply(int r, long status, const void *b, size_t n, int is_error,
              const char *f, int l) {
  gate(is_error ? "MsgError" : "MsgReply", f, l);
  int v = 0;
  if (status < INT_MIN || status > INT_MAX) {
    issue("unsupported", "reply status outside modeled 32-bit range");
    v = error(ENOTSUP);
  } else if (r == 0) {
    issue("pulse_reply", "attempted to reply to rcvid 0");
    v = error(ESRCH);
  } else if (r < 1 || r >= NR || !req[r].used || req[r].receiver < 0 ||
             req[r].closed)
    v = error(ESRCH);
  else if (is_error && status <= 0) {
    issue("unsupported",
          "MsgError restart or nonpositive error is unsupported");
    v = error(ENOTSUP);
  } else {
    Request *q = &req[r];
    Thread *sender = &th[q->sender];
    bytes(q->rbuf, q->rn, b, n);
    q->closed = 1;
    sender->error = is_error ? status : 0;
    sender->result = is_error ? -1 : status;
    sender->state = READY;
  }
  record(is_error ? "MsgError" : "MsgReply", r, v,
         v ? "debt remains open" : "reply debt closes");
  leave();
  return v;
}
int srr_pulse(int c, int p, int code, int value, const char *f, int l) {
  gate("MsgSendPulse", f, l);
  int chid = coid_chid(c), v = 0;
  if (!chid)
    v = error(EBADF);
  else if (p < -1 || p > 255 || code < 0 || code > 127) {
    issue("unsupported", "pulse priority or code outside supported range");
    v = error(ENOTSUP);
  } else {
    int i;
    for (i = 0; i < NR && pulses[i].used; i++) { /* find a free pulse slot */
    }
    if (i == NR) {
      issue("bound", "pulse limit");
      v = error(EAGAIN);
    } else {
      pulses[i] = (Pulse){
          1,
          chid,
          p < 0 ? (tid < 0 ? 10 : th[tid].def.priority) : (p == 0 ? 1 : p),
          code,
          value,
          ++sequence,
          c};
      record("MsgSendPulse", 0, 0, "asynchronous pulse queued");
      int receiver = waiting(chid, 1);
      if (receiver >= 0)
        deliver_pulse(i, receiver);
    }
  }
  leave();
  return v;
}
name_attach_t *srr_name_attach(void *dispatch, const char *name, unsigned flags,
                               const char *f, int l) {
  gate("name_attach", f, l);
  name_attach_t *v = NULL;
  if (dispatch || flags || nnames == NC) {
    issue(
        "unsupported",
        "only local name registration without dispatch or flags is supported");
    errno = ENOTSUP;
  } else {
    int duplicate = 0;
    for (int i = 0; i < nnames; i++)
      if (!strcmp(names[i].name, name))
        duplicate = 1;
    if (duplicate)
      errno = EEXIST;
    else {
      names[nnames].name = name;
      names[nnames].attachment.chid = new_channel();
      v = &names[nnames++].attachment;
    }
  }
  record("name_attach", 0, v ? v->chid : -1,
         "host-local registry; no QNX handshake");
  leave();
  return v;
}
int srr_name_open(const char *name, int flags, const char *f, int l) {
  gate("name_open", f, l);
  int v = -1;
  if (flags) {
    issue("unsupported", "name_open flags are unsupported");
    errno = ENOTSUP;
  } else {
    for (int i = 0; i < nnames; i++)
      if (!strcmp(names[i].name, name))
        v = new_connection(names[i].attachment.chid);
    if (v < 0)
      errno = ENOENT;
  }
  record("name_open", 0, v, "host-local connection; no QNX handshake");
  leave();
  return v;
}
void srr_check(int ok, const char *text, const char *f, int l) {
  if (tid >= 0) {
    pthread_mutex_lock(&mu);
    th[tid].file = f;
    th[tid].line = l;
  }
  checks++;
  if (!ok) {
    failed_checks++;
    issue("assertion", text);
  }
  record("CHECK", 0, ok, text);
  leave();
}
void srr_defer(int r, const char *f, int l) {
  if (tid >= 0) {
    pthread_mutex_lock(&mu);
    th[tid].file = f;
    th[tid].line = l;
  }
  if (r > 0 && r < NR && req[r].used && !req[r].closed)
    req[r].deferred = 1;
  else
    issue("assertion", "invalid deferred rcvid");
  record("DEFER", r, 0, "response delegated; still open");
  leave();
}
