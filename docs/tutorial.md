# Test your QNX message-passing server on a laptop

Written 2026-11-16 for the QNX Global Hackathon. Updated 2026-12-14.

A sensor thread can receive an error request and return without a response.
The caller then stays REPLY-blocked. This tutorial reproduces that state on a
Mac, identifies the open rcvid, and reruns the saved failing choices.
The test models a small QNX SDP 8.0 protocol; it is not a QNX kernel emulator.

## 1. Build the normal request

Install Python 3.9 or newer and a POSIX C compiler. On a clean Mac, `xcode-select --install`
provides clang and python3. On the measured Mac, Apple Clang and pthreads provide
the C runtime. Use a downloaded copy of this repository.

```sh
./srr-explore build examples/sensor.c -o build/sensor
./srr-explore explore build/sensor --json normal.json --html normal.html
```

The two declared threads exchange a test sensor request. The sensor handles
the error branch with MsgReply and the controller resumes. Open normal.html;
select the final event and inspect the closed ledger row. Pulses use the separate
`pulse` test argument and produce rcvid zero.

## 2. Build a generated fault

The faulty programs are generated from the normal source and kept in
examples/generated. Build the one whose error branch lost its MsgReply:

```sh
./srr-explore build examples/generated/sensor-delete_reply.c -o build/sensor-delete_reply
```

The build takes about a second. Optional: to regenerate every fault and rerun
the whole suite (about a minute), run:

```sh
python3 tools/validate.py
python3 tools/verify.py
```

The generator starts from three sensor variants and a separate three-thread pipeline.
It applies delete_reply, reply_to_pulse and reverse_direction without hand-writing
the faulty programs. 12 mutants are compiled and tested. Diffs are retained
with the results. This command runs entirely offline. The separate recorded
official-snippet result requires a private, permitted excerpt cache; source
provenance and that optional command are documented in docs/third-party.md.

The measured suite detected 12 of 12 generated mutants.
These are controlled fixtures, not a sample of industrial defects.

## 3. Inspect the unanswered receive

```sh
./srr-explore explore build/sensor-delete_reply --json deleted.json --html deleted.html
```

The shortest observed failure has 5 scheduling decisions.
Open deleted.html. Select RECEIVED or EXIT to inspect its C source line. The state table shows the controller becoming REPLY-blocked.
The receive opens a ledger row; no successful MsgReply or MsgError closes it.
The sensor exits with that row still open and not handed to a worker, so the
result is a missing_reply finding.
Event numbers describe execution order, not target latency.

## 4. Replay the compiled C

```sh
./srr-explore replay build/sensor-delete_reply deleted.json
```

The CLI selects the saved runnable-thread indices at controlled boundaries and
compares the trace hash. A matching hash reproduces that modeled execution.
Changing the source or choosing a thread that is no longer runnable invalidates
the replay. The HTML event buttons inspect the record without executing C.

## 5. Compare the repair, delegation and pipeline

Open evidence/explorer.html and choose the repaired sensor, delegated reply or repaired pipeline.
The repaired sensor replies before it returns. In the delegated example a worker replies.
In the repaired pipeline both services reply. The normal delegation scenario explored
2,664 complete schedules with zero protocol findings.
SRR_DEFER marks the handoff while keeping the rcvid open. The worker's MsgReply
closes it. An unfinished handoff is unresolved rather than a definite omission.

## Adapt your own bounded test

Keep the supported QNX IPC calls in your server function. Add a small C harness
that creates local channels, binds their receiving thread index, and calls
srr_run with up to three named threads. The host shim represents channels and
rcvid as opaque values. Compile against include/ and inspect the generated trace.
Choose test buffers and a finite request sequence that match the branch under
test. Do not launch extra host threads or introduce unmodeled blocking locks.

The support table in docs/semantics.md covers each API and QNX reference.
Unsupported vector calls and TimerTimeout fail compilation. Priority inheritance,
timer behavior, resource-manager dispatch, name handshakes and target timing are
outside the model. When a run reaches its bound, increase the bound or reduce
the test; the report does not label incomplete exploration as a pass.

## 6. Confirm the blocked client on QNX 8.0

The host model told you which thread stays REPLY-blocked. You can see the same
state on a real QNX 8.0 kernel. You need a free QNX SDP 8.0 license
(qnx.com/getqnx) and a Linux x86_64 host or container with the SDP installed.

```sh
source ~/qnx800/qnxsdp-env.sh
python3 qnx/check-build.py --variant gcc_ntox86_64   # qcc build, writes evidence/qnx-build.log
qnx/make-image.sh ~/vm                               # mkqnximage QEMU image with the binaries
expect qnx/run-qemu.exp ~/vm evidence/qnx-qemu-session.log
```

run-qemu.exp boots the image, runs qnx/run-smoke.sh on the target and leaves
the console log. The normal programs print `NATIVE_QNX8 ... completed`. For the
deleted-reply build, run-smoke.sh starts the program, waits one second and
saves `pidin -p <pid> threads`:

```
     pid tid name                    STATE  Blocked
  426002   1 ./sensor-delete_reply   JOIN   3
  426002   3 ./sensor-delete_reply   REPLY  426002
```

Read the STATE column. The controller (tid 3) is REPLY-blocked: it sent its
request, the sensor received it and returned without MsgReply, and nothing will
wake the controller. The sensor thread is gone from the list. This is the
missing_reply finding from step 3, now on the target. After copying the two
logs to evidence/, `python3 qnx/record-target.py` adds them to
evidence/qnx-build-status.json.
