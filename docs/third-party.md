# Source provenance and distribution

All distributed C, Python, HTML and JavaScript source is written for this project
and covered by LICENSE. The report contains measured test events and generated
metrics. No QNX SDK, kernel code, documentation excerpt, logo, third-party
JavaScript, CHESS, Coyote, CBMC or check-tools source is included.

| Reference | Use here | Distribution |
|---|---|---|
| QNX SDP 8.0 API documentation | Defines the supported protocol rules | Links and factual descriptions only |
| [QNX sample client](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.getting_started/topic/s1_msg_sampcli.html) and [server framework](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.getting_started/topic/s1_msg_Server_framework.html) | Two privately adapted snippets; 30 completed schedules | Original/adapted source and its diffs excluded; hashes and measurements retained |
| CHESS, Coyote, CBMC and QNX tools | Related-work comparison | Links only; no copied code |

QNX's public [licensing page](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.copyright/topic/ic_licensing_coverpage.html)
directs users to component-specific license information. It does not establish
a public redistribution permission for these documentation snippets. Therefore
this repository neither bundles nor automatically downloads them.

`python3 tools/validate.py` runs only original fixtures and requires no network.
For a separate local reproduction, a user who is entitled to use the snippets
can supply their own private excerpt directory with `--official-dir PATH`.
The expected filenames and original hashes are in tools/validate.py; mismatch
stops the adaptation. Generated source/diffs remain in ignored build/.
The recorded official measurement is historical evidence, not a step performed
by the default offline command. No QNX SDK license is needed for the original
host fixtures. A future QNX target run needs its applicable SDK/target license.
