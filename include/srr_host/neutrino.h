#ifndef SRR_NEUTRINO_H
#define SRR_NEUTRINO_H
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#define EOK 0
#define _NTO_SIDE_CHANNEL 0x40000000
#define _PULSE_CODE_MINAVAIL 0
struct _pulse {
  short type, subtype;
  signed char code;
  union {
    int sival_int;
    void *sival_ptr;
  } value;
  int scoid;
};
struct _msg_info {
  int pid, tid, chid, scoid, coid;
  size_t msglen, srcmsglen, dstmsglen;
};
int srr_channel(int, const char *, int);
int srr_connect(unsigned, int, int, unsigned, int, const char *, int);
int srr_detach(int, const char *, int);
long srr_send(int, const void *, size_t, void *, size_t, const char *, int);
int srr_receive(int, void *, size_t, struct _msg_info *, int, int, const char *,
                int);
int srr_reply(int, long, const void *, size_t, int, const char *, int);
int srr_pulse(int, int, int, int, const char *, int);
#define ChannelCreate(f) srr_channel((f), __FILE__, __LINE__)
#define ConnectAttach(n, p, c, i, f)                                           \
  srr_connect((n), (p), (c), (i), (f), __FILE__, __LINE__)
#define ConnectDetach(c) srr_detach((c), __FILE__, __LINE__)
#define MsgSend(c, s, n, r, m)                                                 \
  srr_send((c), (s), (n), (r), (m), __FILE__, __LINE__)
#define MsgReceive(c, b, n, i)                                                 \
  srr_receive((c), (b), (n), (i), 0, 0, __FILE__, __LINE__)
#define MsgReceive_r(c, b, n, i)                                               \
  srr_receive((c), (b), (n), (i), 0, 1, __FILE__, __LINE__)
#define MsgReceivePulse(c, b, n, i)                                            \
  srr_receive((c), (b), (n), (i), 1, 0, __FILE__, __LINE__)
#define MsgReply(r, s, b, n)                                                   \
  srr_reply((r), (s), (b), (n), 0, __FILE__, __LINE__)
#define MsgError(r, e) srr_reply((r), (e), NULL, 0, 1, __FILE__, __LINE__)
#define MsgSendPulse(c, p, k, v)                                               \
  srr_pulse((c), (p), (k), (v), __FILE__, __LINE__)
/* Unsupported kernel operations fail at compilation rather than becoming
 * no-ops. */
int MsgSendv(int, ...) __attribute__((error("SRR: MsgSendv is unsupported")));
int MsgReceivev(int, ...)
    __attribute__((error("SRR: MsgReceivev is unsupported")));
int MsgReplyv(int, ...) __attribute__((error("SRR: MsgReplyv is unsupported")));
int TimerTimeout(int, ...)
    __attribute__((error("SRR: TimerTimeout is unsupported")));
int ChannelDestroy(int)
    __attribute__((error("SRR: ChannelDestroy is unsupported")));
#endif
