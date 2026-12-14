#include "srr.h"
#include <string.h>
static int c1, c2, c3, k1, k2, k3, rc;
static void *receive_reply(void *arg) {
  int mode = (int)(long)arg;
  union {
    struct _pulse p;
    char text[64];
  } b = {0};
  struct _msg_info info = {0};
  int r = MsgReceive(c1, &b, sizeof b, &info);
  SRR_CHECK(r > 0);
  SRR_CHECK(!strcmp(b.text, "request"));
  SRR_CHECK(info.srcmsglen == 8 && info.msglen == 8);
  if (mode == 1)
    SRR_CHECK(MsgError(r, EINVAL) == 0);
  else {
    SRR_CHECK(MsgReply(r, 7, "reply", 6) == 0);
    SRR_CHECK(MsgReply(r, 0, NULL, 0) == -1 && errno == ESRCH);
  }
  SRR_RETURN();
}
static void *client(void *arg) {
  char out[32] = {0};
  int status = MsgSend(k1, "request", 8, out, sizeof out);
  if ((long)arg == 1)
    SRR_CHECK(status == -1 && errno == EINVAL);
  else
    SRR_CHECK(status == 7 && !strcmp(out, "reply"));
  SRR_RETURN();
}
static void *pulse_receiver(void *arg) {
  struct _pulse p = {0};
  int r = (long)arg ? MsgReceivePulse(c1, &p, sizeof p, NULL)
                    : MsgReceive(c1, &p, sizeof p, NULL);
  SRR_CHECK(r == 0);
  SRR_CHECK(p.code == 12 && p.value.sival_int == 99);
  SRR_RETURN();
}
static void *pulse_sender(void *arg) {
  (void)arg;
  SRR_CHECK(MsgSendPulse(k1, 10, 12, 99) == 0);
  SRR_RETURN();
}
static void *error_receiver(void *arg) {
  (void)arg;
  char b[32];
  errno = E2BIG;
  SRR_CHECK(MsgReceive_r(31, b, sizeof b, NULL) == -ESRCH && errno == E2BIG);
  SRR_CHECK(MsgReceive(31, b, sizeof b, NULL) == -1 && errno == ESRCH);
  SRR_CHECK(MsgReply(19, 0, NULL, 0) == -1 && errno == ESRCH);
  SRR_CHECK(ConnectAttach(0, 0, 31, 0, 0) == -1 && errno == ESRCH);
  int c = ConnectAttach(0, 0, c1, 0, 0);
  SRR_CHECK(c > 0 && ConnectDetach(c) == 0);
  SRR_CHECK(MsgSend(c, "", 1, b, sizeof b) == -1 && errno == EBADF);
  SRR_RETURN();
}
static void *named_server(void *arg) {
  (void)arg;
  char b[64];
  int r = MsgReceive(c1, b, sizeof b, NULL);
  SRR_CHECK(r > 0);
  SRR_CHECK(MsgReply(r, 0, "named", 6) == 0);
  SRR_RETURN();
}
static void *named_client(void *arg) {
  (void)arg;
  int c = name_open("sensor", 0);
  char b[64] = {0};
  SRR_CHECK(c > 0);
  SRR_CHECK(MsgSend(c, "x", 2, b, sizeof b) == 0 && !strcmp(b, "named"));
  SRR_CHECK(name_close(c) == 0);
  SRR_RETURN();
}
static void *late_server(void *arg) {
  (void)arg;
  char b[64];
  int r = MsgReceive(c1, b, sizeof b, NULL);
  SRR_CHECK(r > 0);
  MsgSendPulse(k2, 10, 12, 99);
  MsgReply(r, 0, NULL, 0);
  SRR_RETURN();
}
static void *late_worker(void *arg) {
  (void)arg;
  struct _pulse p;
  SRR_CHECK(MsgReceivePulse(c2, &p, sizeof p, NULL) == 0);
  SRR_RETURN();
}
static void *basic_client(void *arg) {
  (void)arg;
  char b[64];
  MsgSend(k1, "request", 8, b, sizeof b);
  SRR_RETURN();
}
static void *worker_reply(void *arg) {
  (void)arg;
  struct _pulse p;
  MsgReceivePulse(c2, &p, sizeof p, NULL);
  SRR_CHECK(rc > 0);
  SRR_CHECK(MsgReply(rc, 0, "worker", 7) == 0);
  SRR_RETURN();
}
static void *delegator(void *arg) {
  (void)arg;
  char b[64];
  rc = MsgReceive(c1, b, sizeof b, NULL);
  SRR_DEFER(rc);
  MsgSendPulse(k2, 10, 12, 99);
  SRR_RETURN();
}
static void *unresolved(void *arg) {
  (void)arg;
  char b[64];
  rc = MsgReceive(c1, b, sizeof b, NULL);
  SRR_DEFER(rc);
  SRR_RETURN();
}
static void *escape_server(void *arg) {
  (void)arg;
  char b[64];
  rc = MsgReceive(c1, b, sizeof b, NULL);
  SRR_DEFER(rc);
  MsgSendPulse(k3, 10, 12, 99);
  SRR_CHECK(MsgSend(k2, "callback", 9, b, sizeof b) == 0);
  SRR_RETURN();
}
static void *escape_client(void *arg) {
  (void)arg;
  char b[64];
  SRR_CHECK(MsgSend(k1, "request", 8, b, sizeof b) == 0);
  int r = MsgReceive(c2, b, sizeof b, NULL);
  SRR_CHECK(r > 0);
  SRR_CHECK(MsgReply(r, 0, NULL, 0) == 0);
  SRR_RETURN();
}
static void *escape_worker(void *arg) {
  (void)arg;
  struct _pulse p;
  MsgReceivePulse(c3, &p, sizeof p, NULL);
  SRR_CHECK(MsgReply(rc, 0, NULL, 0) == 0);
  SRR_RETURN();
}
static void *cycle_server(void *arg) {
  (void)arg;
  char b[64];
  int r = MsgReceive(c1, b, sizeof b, NULL);
  MsgSend(k2, "nested", 7, b, sizeof b);
  MsgReply(r, 0, NULL, 0);
  SRR_RETURN();
}
static void *priority_server(void *arg) {
  (void)arg;
  char b[64];
  int r = MsgReceive(c1, b, sizeof b, NULL);
  int first = b[0];
  MsgReply(r, 0, NULL, 0);
  r = MsgReceive(c1, b, sizeof b, NULL);
  MsgReply(r, 0, NULL, 0);
  SRR_CHECK(first == 'H');
  SRR_RETURN();
}
static void *priority_client(void *arg) {
  char b[64];
  const char *text = (long)arg ? "H" : "L";
  MsgSend(k1, text, 2, b, sizeof b);
  SRR_RETURN();
}
static void *short_receiver(void *arg) {
  (void)arg;
  char b;
  SRR_CHECK(MsgReceivePulse(c1, &b, 1, NULL) == -1 && errno == EFAULT);
  SRR_RETURN();
}
static void *trunc_server(void *arg) {
  (void)arg;
  char b[3] = {0};
  struct _msg_info i;
  int r = MsgReceive(c1, b, sizeof b, &i);
  SRR_CHECK(!memcmp(b, "req", 3) && i.msglen == 3 && i.srcmsglen == 8);
  MsgReply(r, 0, "abcdef", 7);
  SRR_RETURN();
}
static void *trunc_client(void *arg) {
  (void)arg;
  char b[3];
  SRR_CHECK(MsgSend(k1, "request", 8, b, sizeof b) == 0 &&
            !memcmp(b, "abc", 3));
  SRR_RETURN();
}
static void *pulse_first_server(void *arg) {
  (void)arg;
  struct _pulse p;
  int r = MsgReceive(c1, &p, sizeof p, NULL);
  SRR_CHECK(r == 0 && p.code == 12);
  char b[64];
  r = MsgReceive(c1, b, sizeof b, NULL);
  SRR_CHECK(r > 0);
  MsgReply(r, 0, NULL, 0);
  SRR_RETURN();
}
static void *pulse_filter_server(void *arg) {
  (void)arg;
  struct _pulse p;
  int r = MsgReceivePulse(c1, &p, sizeof p, NULL);
  SRR_CHECK(r == 0 && p.code == 12);
  char b[64];
  r = MsgReceive(c1, b, sizeof b, NULL);
  SRR_CHECK(r > 0);
  MsgReply(r, 0, NULL, 0);
  SRR_RETURN();
}
int main(int argc, char **argv) {
  const char *test = argc > 1 ? argv[1] : "reply";
  c1 = ChannelCreate(0);
  c2 = ChannelCreate(0);
  k1 = ConnectAttach(0, 0, c1, 0, 0);
  k2 = ConnectAttach(0, 0, c2, 0, 0);
  srr_bind(c1, 0);
  srr_bind(c2, 2);
  srr_thread t[3] = {{"server", receive_reply, NULL, 10},
                     {"client", client, NULL, 10},
                     {"worker", pulse_receiver, NULL, 10}};
  int n = 2;
  if (!strcmp(test, "error")) {
    t[0].arg = t[1].arg = (void *)1;
  } else if (!strcmp(test, "pulse") || !strcmp(test, "pulse-only") ||
             !strcmp(test, "short-pulse")) {
    t[0].entry = !strcmp(test, "short-pulse") ? short_receiver : pulse_receiver;
    t[0].arg = (void *)(long)!strcmp(test, "pulse-only");
    t[1].entry = pulse_sender;
  } else if (!strcmp(test, "errors")) {
    t[0].entry = error_receiver;
    n = 1;
  } else if (!strcmp(test, "named")) {
    name_attach_t *a = name_attach(NULL, "sensor", 0);
    c1 = a->chid;
    srr_bind(c1, 0);
    t[0].entry = named_server;
    t[1].entry = named_client;
  } else if (!strcmp(test, "delay")) {
    n = 3;
    t[0].entry = late_server;
    t[1].entry = basic_client;
    t[2].entry = late_worker;
  } else if (!strcmp(test, "delegate")) {
    n = 3;
    t[0].entry = delegator;
    t[1].entry = basic_client;
    t[2].entry = worker_reply;
  } else if (!strcmp(test, "unresolved")) {
    t[0].entry = unresolved;
    t[1].entry = basic_client;
  } else if (!strcmp(test, "cycle")) {
    t[0].entry = cycle_server;
    t[1].entry = basic_client;
    srr_bind(c2, 1);
  } else if (!strcmp(test, "priority")) {
    n = 3;
    t[0].entry = priority_server;
    t[1].entry = t[2].entry = priority_client;
    t[1].arg = 0;
    t[2].arg = (void *)1;
    t[2].priority = 20;
  } else if (!strcmp(test, "trunc")) {
    t[0].entry = trunc_server;
    t[1].entry = trunc_client;
  } else if (!strcmp(test, "pulse-priority")) {
    n = 3;
    t[0].entry = pulse_first_server;
    t[1].entry = basic_client;
    t[2].entry = pulse_sender;
  } else if (!strcmp(test, "pulse-filter")) {
    n = 3;
    t[0].entry = pulse_filter_server;
    t[1].entry = basic_client;
    t[2].entry = pulse_sender;
  } else if (!strcmp(test, "delegate-cycle-escape")) {
    n = 3;
    c3 = ChannelCreate(0);
    k3 = ConnectAttach(0, 0, c3, 0, 0);
    srr_bind(c2, 1);
    srr_bind(c3, 2);
    t[0].entry = escape_server;
    t[1].entry = escape_client;
    t[2].entry = escape_worker;
  }
  return srr_run(t, n);
}
