# Related tools and the scope of this project

Systematic schedule exploration and replay are established techniques.
[Microsoft CHESS](https://www.microsoft.com/en-us/research/project/chess-find-and-reproduce-heisenbugs-in-concurrent-programs/)
repeatedly runs managed and native concurrent tests under different interleavings
and reproduces a failing interleaving.
[Microsoft Coyote](https://github.com/microsoft/coyote) controls concurrent C#
execution and deterministically reproduces bugs.
[CBMC](https://www.cprover.org/cbmc/) checks bounded C/C++ properties with a
symbolic model. None of those methods is claimed as an invention here.

| Existing approach | What it already does | What SRR Explorer adds in this small QNX host workflow |
|---|---|---|
| CHESS / Coyote | Controlled schedules and reproducible failures | A C shim for QNX Send-Receive-Reply state, positive rcvid ownership, pulse rcvid zero, and an event-by-event reply-debt ledger |
| CBMC | Bounded verification of C/C++ properties | Direct host compilation and concrete IPC traces; no symbolic proof or whole-program coverage claim |
| QNX Momentics System Profiler | Records target system activity for inspection | A pre-target bounded test of selected message-handling branches on a laptop |
| qnx-ports/check-tools | Turns port test logs into JUnit XML for APKBUILD check(); it does not control thread order or track replies | Explores thread orders and saves a replayable run of the supported local synchronous IPC protocol |

The contribution is the QNX protocol model, the undelegated-versus-pending debt
classification, and the paired CLI/HTML evidence. It remains a small developer
tool. It has no measured adoption, target timing comparison, certification
claim, or independent industrial defect corpus.

QNX profiler reference:
[Analyzing kernel activity](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.ide.userguide/topic/sysprofiler_analyzing_kernel.html).
Check-tools source: [qnx-ports/check-tools](https://github.com/qnx-ports/check-tools).
Reviewed 2026-11-16; check-tools row corrected 2026-12-14. No code from those projects is incorporated.

For the same deleted-reply fixture, the QNX System Profiler can show kernel
activity and a sender's blocked state after the test runs on a target. The
developer then relates that trace to the receive/reply branch. SRR Explorer
instead runs the bounded branch on the host, lists the selected IPC order,
marks the unanswered receive, and saves that exact modeled execution for replay.
This comparison describes the workflows; no profiler benchmark or feature
exclusivity claim has been measured.
