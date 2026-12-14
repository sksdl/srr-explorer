/* A front-end service forwards a request to a separate processing stage. */
#include "srr.h"
#include <string.h>

static int chid, coid, backend_chid, backend_coid, callback_chid, callback_coid;
static int pulse_mode;

static void *backend(void *unused) {
  (void)unused;
  union {
    struct _pulse pulse;
    char bytes[64];
  } msg = {0};
  int r = MsgReceive(backend_chid, &msg, sizeof msg, NULL);
  if (r > 0)
    MsgReply(r, 0, "processed", 10);
  SRR_RETURN();
}

static void *front(void *unused) {
  (void)unused;
  union {
    struct _pulse pulse;
    char bytes[64];
  } msg = {0};
  int rcvid = MsgReceive(chid, &msg, sizeof msg, NULL);
  if (rcvid > 0) {
    int request = 0;
    char processed[32] = {0};
    memcpy(&request, &msg, sizeof request);
    MsgSend(backend_coid, &request, sizeof request, processed,
            sizeof processed);
    if (request < 0) {
            MsgSend(callback_coid, &request, sizeof request, NULL, 0);
      MsgReply(rcvid, 7, "pipeline-error", 15); /* MUTATE_REPLY */
    } else {
      MsgReply(rcvid, 0, processed, sizeof processed);
    }
  } else if (rcvid == 0) {
    MsgSendPulse(backend_coid, 10, 12, 99);
    (void)msg.pulse.value.sival_int; /* MUTATE_PULSE */
  }
  SRR_RETURN();
}

static void *client(void *unused) {
  (void)unused;
  int request = -1;
  char reply[32] = {0};
  if (pulse_mode)
    MsgSendPulse(coid, 10, 12, 99);
  else
    MsgSend(coid, &request, sizeof request, reply, sizeof reply);
  SRR_RETURN();
}

int main(int argc, char **argv) {
  pulse_mode = argc > 1 && !strcmp(argv[1], "pulse");
  chid = ChannelCreate(0);
  coid = ConnectAttach(0, 0, chid, _NTO_SIDE_CHANNEL, 0);
  callback_chid = ChannelCreate(0);
  callback_coid = ConnectAttach(0, 0, callback_chid, _NTO_SIDE_CHANNEL, 0);
  backend_chid = ChannelCreate(0);
  backend_coid = ConnectAttach(0, 0, backend_chid, _NTO_SIDE_CHANNEL, 0);
  srr_bind(chid, 0);
  srr_bind(callback_chid, 1);
  srr_bind(backend_chid, 2);
  srr_thread threads[] = {{"front", front, NULL, 10},
                          {"client", client, NULL, 10},
                          {"backend", backend, NULL, 10}};
  return srr_run(threads, 3);
}
