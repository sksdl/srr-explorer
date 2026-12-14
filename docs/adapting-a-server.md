# Put a server branch in a bounded host test

Keep the supported MsgReceive and MsgReply calls in the branch being tested.
Replace the application startup with a finite, local test harness. This original
example compiles against this repository's shim:

```c
#include "srr.h"
static int channel, connection;
static void *server(void *unused) {
    (void)unused;
    int request = 0;
    int rcvid = MsgReceive(channel, &request, sizeof request, NULL);
    if (rcvid > 0) MsgReply(rcvid, 0, &request, sizeof request);
    return NULL;
}
static void *client(void *unused) {
    (void)unused;
    int request = 42, reply = 0;
    SRR_CHECK(MsgSend(connection, &request, sizeof request,
                      &reply, sizeof reply) == 0);
    SRR_CHECK(reply == 42);
    return NULL;
}
int main(void) {
    channel = ChannelCreate(0);
    connection = ConnectAttach(0, 0, channel, 0, 0);
    srr_bind(channel, 0);
    srr_thread threads[] = {
        {"server", server, NULL, 10}, {"client", client, NULL, 10}
    };
    return srr_run(threads, 2);
}
```

Save as build/branch.c, run `./srr-explore build build/branch.c -o build/branch`,
then `./srr-explore explore build/branch`. Deleting the response produces the
open-debt failure when the server exits. This is a test adaptation, not a binary
replacement for a QNX application.

| Application element | Host test change |
|---|---|
| Separate client and server processes | Two named functions in srr_run |
| Fixed target PID and channel | Local channel/connection created by the harness |
| Infinite server loop | One selected request or another finite sequence |
| Channel receiving thread | Explicit srr_bind contract |
| Response passed to a worker | SRR_DEFER at the handoff; a declared worker replies |
| Hardware, timers or resource-manager setup | Supply test input; keep these services outside the supported branch |

For the two referenced official QNX snippets, the measured client adaptation
changed/added 12 lines and the server 11, including wrappers, the finite loop,
local identifiers and an output label. Added and removed counts are recorded in
evidence/official-measurement.json. The complete source diffs remain in the
author's private research cache. Official source excerpts are not distributed.
The original example above provides a source-complete offline starting point.
No production service has been converted or measured.
