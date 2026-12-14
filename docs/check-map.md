# Supported-subset checks

The 36 checks are the sum of executed SRR_CHECK assertions across ten scenarios.
Shared functions contribute checks separately when run in another scenario;
this is not a count of 36 unique API requirements. Every explored schedule in
these ten scenarios passed. The source is [tests/scenarios.c](../tests/scenarios.c).
Return values and payloads are checked against the linked QNX 8.0 descriptions.

| Scenario; checks | Test functions | Behavior checked | Reference | Outside this check |
|---|---|---|---|---|
| reply; 6 | receive_reply, client | Positive rcvid, request and reply bytes, message lengths, reply status, successful reply returns zero, duplicate reply fails | [MsgReceive](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreceive.html), [MsgReply](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreply.html) | Cross-process faults and target scheduling |
| error; 5 | receive_reply, client | Positive ordinary MsgError closes the request and propagates errno to MsgSend | [MsgError](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgerror.html) | EOK, -1, ERESTART and unblock behavior |
| pulse; 3 | pulse_receiver, pulse_sender | MsgReceive returns zero; application code and integer value survive | [MsgSendPulse](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgsendpulse.html) | Kernel pulses and compression |
| pulse-only; 3 | pulse_receiver, pulse_sender | MsgReceivePulse success returns zero and copies the pulse | [MsgReceivePulse](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreceivepulse.html) | Signals and timeout interruption |
| short-pulse; 2 | short_receiver, pulse_sender | A short pulse buffer produces EFAULT | [MsgReceivePulse](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreceivepulse.html) | Arbitrary invalid memory |
| errors; 6 | error_receiver | Unknown channel/rcvid errors, idle detach, invalid connection; MsgReceive_r preserves errno | [ConnectDetach](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/c/connectdetach.html), [MsgReceive](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreceive.html) | Detach during a pending send |
| named; 5 | named_server, named_client | Host-local registry connects a sender, exchanges bytes and closes an idle connection | [name_open](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/n/name_open.html) | QNX pathname manager and _IO_CONNECT handshake |
| trunc; 2 | trunc_server, trunc_client | Receive and reply copies stop at their buffer lengths; source length is retained | [MsgSend](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgsend.html) | Multipart I/O and memory faults |
| priority; 1 | priority_server, priority_client | The higher-priority already queued sender is received first | [MsgReceive](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreceive.html) | Inheritance and target preemption |
| pulse-filter; 3 | pulse_filter_server, pulse_sender | Pulse-only receive leaves an ordinary message pending; it can then be received | [MsgReceivePulse](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreceivepulse.html) | Compressed pulse counts |

Priority and pulse-filter tests force both senders to enqueue first, then explore
the remaining choices. Each exact prefix and bound is listed in results.md.

Delay, delegation, unfinished delegation, nested cycle and delegate-cycle-escape
are separate protocol regression cases. In the last case the original receiver
is SEND-blocked on a controller that is REPLY-blocked on that receiver, while a
third worker is still READY. The worker replies to the delegated rcvid, allowing
both blocked threads to proceed. The saved trace verifies that this state occurs
and the tool reports no cycle. Graph classification happens only when every
declared thread is blocked or exited.
