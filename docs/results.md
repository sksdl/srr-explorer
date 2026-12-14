# Host test results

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

Measured on macOS-15.7.8-arm64-arm-64bit-Mach-O with Apple clang version 17.0.0 (clang-1700.4.4.1).

The suite includes three sensor variants and a structurally different three-thread pipeline.
These results measure this small suite, not detection accuracy on industrial code.

## Each mutation

| Program | Operator | Schedules | Wall time (ms) | Shortest witness choices | Replay |
|---|---|---:|---:|---:|---|
| sensor | delete_reply | 6 | 140.2 | 5 | match |
| sensor | reply_to_pulse | 19 | 289.1 | 5 | match |
| sensor | reverse_direction | 6 | 261.5 | 5 | match |
| alarm | delete_reply | 6 | 256.0 | 5 | match |
| alarm | reply_to_pulse | 19 | 300.7 | 5 | match |
| alarm | reverse_direction | 6 | 257.6 | 5 | match |
| robot | delete_reply | 6 | 259.1 | 5 | match |
| robot | reply_to_pulse | 19 | 287.3 | 5 | match |
| robot | reverse_direction | 6 | 251.6 | 5 | match |
| pipeline | delete_reply | 441 | 1204.0 | 11 | match |
| pipeline | reply_to_pulse | 2602 | 5733.2 | 6 | match |
| pipeline | reverse_direction | 441 | 1206.1 | 11 | match |

Times include fresh subprocess launch and trace I/O. They vary between runs. All listed frontiers were exhausted under the stated bounds.

## Actual exploration bounds

The CLI default is 2,000 runs and 60 choices. The suite raises its run limit as below. A fixed prefix restricts the test to the stated enqueue/progress condition.

| Scenario | Schedules | Run limit | Choice limit | Initial choices | Remaining frontier |
|---|---:|---:|---:|---|---:|
| reply | 36 | 3,000 | 60 | none | 0 |
| error | 18 | 3,000 | 60 | none | 0 |
| pulse | 19 | 3,000 | 60 | none | 0 |
| pulse-only | 19 | 3,000 | 60 | none | 0 |
| short-pulse | 19 | 3,000 | 60 | none | 0 |
| errors | 1 | 3,000 | 60 | none | 0 |
| named | 40 | 3,000 | 60 | none | 0 |
| trunc | 18 | 3,000 | 60 | none | 0 |
| delay | 6,975 | 12,000 | 60 | none | 0 |
| delegate | 2,664 | 3,000 | 60 | none | 0 |
| unresolved | 6 | 3,000 | 60 | none | 0 |
| cycle | 6 | 3,000 | 60 | none | 0 |
| priority | 63 | 3,000 | 60 | 1,1,2,2 | 0 |
| pulse-filter | 24 | 3,000 | 60 | 1,1,2,2 | 0 |
| delegate-cycle-escape | 21 | 3,000 | 60 | 1,1,0,0,0,0 | 0 |

Pipeline baselines use 12,000 runs; other mutation and baseline tests use 3,000 runs. All use 60 choices and no fixed prefix. The recorded official pair uses the same limits. For example, after building tests/scenarios.c: `./srr-explore explore build/scenarios --max-runs 12000 --max-steps 60 --args delay`. The corresponding delegation command uses `--max-runs 3000 --args delegate`. tools/validate.py executes these settings directly.

The 36 assertions include repeated shared checks in ten scenarios, not 36 unique requirements. See check-map.md for rule/function/coverage mapping.

We also adapted the QNX Getting Started client and server examples privately (30 schedules, all completed). QNX documentation text is not redistributed, so this check cannot be rerun from the repository; hashes and line counts are in evidence/official-measurement.json. Provenance is in third-party.md.

## QNX 8.0 target smoke

| Item | Result |
|---|---|
| Toolchain | QNX SDP 8.0, qcc -Vgcc_ntox86_64 (GCC 12.2.0), -Wall -Wextra -Werror |
| Built | sensor, pipeline, scenarios, sensor-delete_reply, pipeline-delete_reply (exit 0) |
| Target | QNX OS 8.0.0 x86_64 on QEMU 6.2 without KVM, image from mkqnximage --type=qemu --arch=x86_64 |
| Normal runs | 10 of 10 completed, 0 failed checks (sensor and pipeline with and without a pulse; six scenarios cases) |
| Deleted reply | pidin: controller tid 3 REPLY-blocked, sensor thread exited, main tid 1 in JOIN |

Logs: evidence/qnx-build.log, evidence/qnx-target.log, evidence/qnx-missing-reply.log, evidence/qnx-qemu-session.log. No target timing comparison was made; the native harness runs under the QNX scheduler, so it does not replay host schedules.
