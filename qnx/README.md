# Build and run the same fixtures on QNX 8.0

The C examples and tests include `srr.h`. With `__QNX__`, it includes the real
`<sys/neutrino.h>` and `<sys/dispatch.h>` from the SDP. On the host it includes
`srr_host/` instead. The QNX link uses `native.c`, which runs the declared
threads as ordinary pthreads under the QNX kernel scheduler; the host scheduler,
message queues and trace implementation are not linked.

## Tested setup (2026-12-14)

| Item | Value |
|---|---|
| SDP | QNX SDP 8.0 (baseline com.qnx.qnx800 with current patches), free non-commercial license |
| Installer | QNX Software Center 2.0.4 command line (`qnxsoftwarecenter_clt`) |
| Build host | x86_64 Ubuntu 22.04 container on an Apple silicon Mac (SDP 8.0 host tools are Linux/Windows only) |
| Compiler | `qcc -Vgcc_ntox86_64`, GCC 12.2.0 |
| Target | QNX OS 8.0.0 x86_64 on QEMU 6.2, TCG without KVM, no network |
| Image | `mkqnximage --type=qemu --arch=x86_64 --graphics=no --ssh-ident=none` |

## Steps

From the repository root, after `source ~/qnx800/qnxsdp-env.sh`:

```sh
python3 qnx/check-build.py --variant gcc_ntox86_64   # writes evidence/qnx-build.log
qnx/make-image.sh ~/vm                               # adds build/qnx/* via data_files.custom
expect qnx/run-qemu.exp ~/vm evidence/qnx-qemu-session.log
```

`make-image.sh` places the five binaries and `run-smoke.sh` in
/data/home/qnxuser/srr on the image. `run-qemu.exp` boots the image on the serial
console, runs `sh run-smoke.sh` there and prints both target logs. Copy the two
logs from the console log into evidence/qnx-target.log and
evidence/qnx-missing-reply.log, then run `python3 qnx/record-target.py`.
For an AArch64 target use `--variant gcc_ntoaarch64le` and an aarch64le image.

## Expected output

evidence/qnx-target.log has `uname -a` and ten lines of the form
`NATIVE_QNX8 checks=N failed=0 completed` (sensor and pipeline with and
without a pulse, then six scenarios cases). Host prefix tests such as `priority`
and `pulse-filter` need a controlled queued condition and are not in this list.

evidence/qnx-missing-reply.log is the pidin snapshot of the deleted-reply sensor
build, taken one second after start:

```
     pid tid name                         thread name          STATE          Blocked
  426002   1 ./sensor-delete_reply        1                    JOIN           3
  426002   3 ./sensor-delete_reply        3                    REPLY          426002
```

The controller (tid 3) is REPLY-blocked on its own process's channel and the
sensor thread has exited. The host tool reports the same program as
missing_reply with the sensor's return line. Native runs give completion and
assertion output only; deterministic JSON replay belongs to the host tool.

Build and target status: evidence/qnx-build-status.json.
QNX Everywhere: https://qnx.software/en/developers/get-started/qnx-everywhere
