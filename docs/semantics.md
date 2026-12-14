# QNX 8.0 semantics modeled by SRR Explorer

The shim targets the local synchronous message-passing API in QNX SDP 8.0.
It compiles a small C test program on a POSIX host. It models protocol state;
its structures and identifiers are host representations, not the QNX ABI.

| API | Preserved behavior | QNX 8.0 reference |
|---|---|---|
| ChannelCreate | A local channel identifier; flags must be zero. Declare its single receiving thread with srr_bind. | [ChannelCreate](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/c/channelcreate.html) |
| ConnectAttach | Connect to a known local channel. nd=0, pid=0 or getpid(), flags=0, index=0 or _NTO_SIDE_CHANNEL. Identifiers are opaque host handles. | [ConnectAttach](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/c/connectattach.html) |
| ConnectDetach | Close an idle local connection; later sends return an error. Detaching during an outstanding send is reported as unsupported. | [ConnectDetach](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/c/connectdetach.html) |
| name_attach | Register a host-local name and create a channel. No dispatch object or flags. | [name_attach](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/n/name_attach.html) |
| name_open / name_close | Look up a host-local name and close its idle connection. The QNX pathname manager and _IO_CONNECT handshake are outside this model. | [name_open](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/n/name_open.html), [name_close](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/n/name_close.html) |
| MsgSend | SEND-blocked until reception, then REPLY-blocked until a successful reply or error response. Return the response status; copy bounded payload bytes. | [MsgSend](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgsend.html) |
| MsgReceive / MsgReceive_r | Positive rcvid for a message, zero for a pulse. Empty channel blocks the receiver. Queued senders are ordered by declared priority, then arrival. MsgReceive_r returns negative error codes without setting errno. | [MsgReceive](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreceive.html) |
| MsgReply | Only a received, open rcvid can close debt. A different declared thread may reply. A second reply fails. Copy at most the sender's reply buffer length. Success returns zero. | [MsgReply](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreply.html) |
| MsgError | Positive ordinary errors close debt and make MsgSend return -1 with the supplied errno. EOK, -1 and ERESTART restart/unblock behavior are outside this model. | [MsgError](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgerror.html) |
| MsgSendPulse | Nonblocking local pulse with code and integer value; priority -1 uses the declared sender priority, zero becomes one. Supported application codes are 0..127. Compression and kernel-generated pulses are outside this model. | [MsgSendPulse](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgsendpulse.html) |
| MsgReceivePulse | Receive only pulses, leaving ordinary messages pending. Return zero on success. A short pulse buffer reports EFAULT and consumes the pulse. | [MsgReceivePulse](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreceivepulse.html) |

## Scope and bounds

One to three declared threads run one C segment at a time. The scheduler pauses
before IPC calls and at thread start/exit; assertions and ownership annotations
add trace events without adding scheduling choices. Every explored execution
starts in a fresh process. A fixed prefix selects runnable thread indices at
these boundaries; the remaining choices use a deterministic default.

The explorer branches at each alternative runnable thread. It reports the number
of unique full choice sequences, whether the frontier was exhausted, and both
the run bound and per-run choice bound. It uses no state merging or reduction.
The shortest witness is the shortest observed full choice sequence, including
thread start/exit. When exploration is complete for a finite example, this is
the shortest sequence in that declared model. It is not a reduced source patch
or a proof about every QNX schedule.

The default choice bound is 60, with at most 3 declared threads, 31 channels,
31 simultaneous connection slots, 63 total sends and 64 queued pulses. Capacity
or choice exhaustion is a `bound` result. Each C segment must reach another
boundary within two seconds; the host watchdog reports `unsupported` otherwise.
Compiler errors expose unsupported vector IPC, TimerTimeout and ChannelDestroy.
Unknown SDK headers and APIs also fail compilation.

QNX priority inheritance, time slicing, cross-process address spaces, signals,
timeouts, resource-manager dispatch, multipart I/O, pulse compression, connection
handshake messages and faults from arbitrary invalid pointers are outside this
model. Buffer validity and race-free C segments are the harness author's
responsibility. No extra threads may be started outside srr_run. The shim accepts
ordinary 32-bit reply statuses and valid test buffers. QNX scheduling and
inheritance can change which paths occur on a target; the host wait graph is
only a graph of the chosen modeled execution.

## Findings and ownership

- `pulse_reply` reports a response call with rcvid zero.
- `missing_reply` reports quiescence with an open, undelegated debt whose receiver exited.
- `send_cycle` reports a cycle in the modeled wait graph. SEND edges need the
  declared single-receiver channel contract; REPLY edges point at the receiver.
- `unresolved` preserves debt marked with SRR_DEFER when no declared worker finishes it.
- `stalled` reports quiescence without an established cycle or definite exited-owner omission.
- `bound`, `unsupported` and `assertion` remain separate from protocol findings.

SRR_DEFER is a harness annotation, not a QNX API. It never closes debt or wakes a
sender. Without this annotation the tool cannot infer an out-of-function
ownership transfer. It does not label a live delayed server as a missing reply.
Replies from another declared thread are permitted by the MsgReply process-wide
contract, and the normal delegation case tests that behavior.

Wait-graph classification runs only at global quiescence, when no declared
thread is READY. An apparent cycle through an original receiver is not a finding
while a delegated worker can still run. The delegate-cycle-escape regression
forces that temporary cycle; its worker replies, releases the controller, and
all 21 explored continuations finish normally. A channel must keep its declared
single receiver throughout the test. Multiple receivers require a different model.

Target smoke runs on QNX 8.0 in QEMU are in evidence/qnx-target.log and
evidence/qnx-missing-reply.log. No target timing comparison has been performed.
