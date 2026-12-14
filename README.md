# SRR Explorer

Find QNX 8.0 message-server branches that never call MsgReply, see the C line that
left the client REPLY-blocked, and replay the failing thread order on a Mac.

Demo video (2:53): https://youtu.be/bAIpueXX3-E. The same fault on QNX 8.0 in QEMU
starts at 1:35. Built for the QNX Global Hackathon 2026.

## Try it

Requires Python 3.9 or newer, a POSIX C compiler and pthreads. No QNX license is
needed for the host tool. Tested on Apple silicon macOS 15, Apple Clang 17.
On a clean Mac, `xcode-select --install` provides clang and python3.

```sh
./srr-explore build examples/generated/sensor-delete_reply.c -o build/sensor-delete_reply
./srr-explore explore build/sensor-delete_reply --json deleted.json --html deleted.html
./srr-explore replay build/sensor-delete_reply deleted.json
```

Open deleted.html. The source panel and reply ledger show the MsgReceive line that took
the request and the return line that left the controller REPLY-blocked. The CLI runs the
compiled C; the HTML page steps through saved runs. evidence/explorer.html compares
faults, repairs and a three-thread service chain. Build examples/sensor.c the same way
to see the version that replies complete all 18 schedules.

## Regenerate the suite

```sh
python3 tools/validate.py
python3 tools/verify.py
./srr-explore replay build/sensor-delete_reply evidence/sensor-delete_reply.json
```

The suite is offline and takes about a minute. Original-source variants are in examples/generated.
The separately recorded official measurement is documented in docs/third-party.md.

## Why it matters on QNX

QNX is a microkernel. Drivers, file systems and most system services are server processes
that clients reach through MsgSend, so every one of them carries the same rule. One
forgotten reply leaves the client blocked for as long as the server process lives, unless
the client armed a kernel timeout. QNX runs in more than 275 million vehicles and in
medical and factory systems, where a blocked control or alarm thread can stop a machine.

The intended user is an engineer who changes a server's error handling or hands a request
to a worker thread. Before the change reaches a shared target or test rig, a bounded
SRR Explorer test runs in the pull request's CI job and attaches the HTML report to the
review. The reviewer sees the line that left the client waiting. The send_cycle check
follows QNX's own guidance that two threads should never send to each other
([Robust implementations with Send/Receive/Reply](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.sys_arch/topic/ipc_Robust.html)).
Timing, priority inheritance and device behavior still need the real-time target; this
check removes one class of protocol mistakes before that target time is spent.

## QNX support evidence

With QNX SDP 8.0 and `qcc -Vgcc_ntox86_64` (GCC 12.2.0), all five test programs
build with -Wall -Wextra -Werror. On a QNX 8.0 x86_64 QEMU image, the ten normal
runs complete with zero failed checks. In the deleted-reply sensor build, pidin
shows the controller thread (tid 3) REPLY-blocked after the sensor thread has
exited, the same state the host ledger reports for that program:

```
     pid tid name                    STATE  Blocked
  426002   1 ./sensor-delete_reply   JOIN   3
  426002   3 ./sensor-delete_reply   REPLY  426002
```

Tid 1 is main waiting to join the controller. Full logs: evidence/qnx-build.log,
evidence/qnx-target.log, evidence/qnx-missing-reply.log.

- include/srr.h selects real SDP headers under `__QNX__` and srr_host/ on the host.
- qnx/Makefile builds the same examples/tests with qcc and qnx/native.c.
- src/runtime.c schedules segments; src/ipc.c implements local IPC;
  src/trace.c emits the ledger and examines the wait graph.
- docs/semantics.md links API rules to QNX 8.0 references.
- docs/check-map.md maps the executed assertion sites and ten scenarios.
- qnx/README.md: SDP version, QEMU image steps, the smoke run and its expected output.

## Measured host results

| Test | Measured host result |
|---|---|
| Supported-subset checks | 36/36 executed assertions across 10 scenarios |
| Mechanically generated mutations | 4 programs × 3 operators = 12 mutants; 12 detected, 0 missed |
| Normal delayed reply | 6,975 completed schedules, zero protocol findings |
| Normal delegated reply | 2,664 completed schedules, zero protocol findings |
| Unfinished delegation | 6 schedules reported as unresolved |
| Delegated worker escapes a temporary cycle | 21 completed continuations; zero protocol findings |
| Sensor with a deleted reply | 6 schedules in under half a second of host time; shortest failing schedule has 5 scheduling decisions |
| Saved mutant replay | 12/12 trace hashes matched |

We also adapted the QNX Getting Started client and server examples privately (30 schedules, all completed). QNX documentation text is not redistributed, so this check cannot be rerun from the repository; hashes and line counts are in evidence/official-measurement.json.

Per-mutation values and bounds: [docs/results.md](docs/results.md).
Independent offline trace checks: 142 passed.

## Scope

One to three declared threads, one receiver per channel, and race-free C
segments that finish between IPC boundaries. A server's receive loop is tested
with a finite request sequence. Use srr_bind for receiver ownership,
SRR_DEFER for response handoff and SRR_RETURN to record the actual return line.
Default bounds are 2,000 runs and 60 choices, with an explicit incomplete frontier.
Priority inheritance, timers, vector IPC, resource managers, name handshakes and
target timing require separate target testing. The fixtures are a small test suite.

## What's next

Repeat the target smoke on Raspberry Pi hardware, add kernel scheduling cases
and try an independent QNX service.

## Tutorial and license

[Test your QNX message-passing server on a laptop](docs/tutorial.md).
MIT, copyright 2026 Yunbin Park. Third-party references retain their own rights.
