/* Bounded robotic sensor request. Values are test inputs, not patient
 * measurements. */
#include "srr.h"
#include <string.h>
static int chid, coid, callback_chid, callback_coid, pulse_mode;
static void *sensor(void *unused) {
  (void)unused;
  union {
    struct _pulse pulse;
    char bytes[64];
  } msg = {0};
  int rcvid = MsgReceive(chid, &msg, sizeof msg, NULL);
  if (rcvid > 0) {
    int request = 0;
    memcpy(&request, &msg, sizeof request);
    if (request < 0) {
            MsgSend(callback_coid, &request, sizeof request, NULL, 0);
      MsgReply(rcvid, 7, "sensor-error", 13); /* MUTATE_REPLY */
    } else {
      MsgReply(rcvid, 0, "sensor-ok", 10);
    }
  } else if (rcvid == 0) {
    (void)msg.pulse.value.sival_int; /* MUTATE_PULSE */
  }
  SRR_RETURN();
}
static void *controller(void *unused) {
  (void)unused;
  int request = -1;
  char reply[32] = {0};
  if (pulse_mode)
    MsgSendPulse(coid, 10, 12, 99);
  else
    (void)MsgSend(coid, &request, sizeof request, reply, sizeof reply);
  SRR_RETURN();
}
int main(int argc, char **argv) {
  pulse_mode = argc > 1 && !strcmp(argv[1], "pulse");
  chid = ChannelCreate(0);
  coid = ConnectAttach(0, 0, chid, _NTO_SIDE_CHANNEL, 0);
  callback_chid = ChannelCreate(0);
  callback_coid = ConnectAttach(0, 0, callback_chid, _NTO_SIDE_CHANNEL, 0);
  srr_bind(chid, 0);
  srr_bind(callback_chid, 1);
  srr_thread threads[] = {{"sensor", sensor, NULL, 10},
                          {"controller", controller, NULL, 10}};
  return srr_run(threads, 2);
}
