#!/bin/sh
# Run only on a licensed QNX 8.0 target, from the copied build/qnx directory.
set -eu
uname -a > qnx-target.log
./sensor >> qnx-target.log 2>&1
./sensor pulse >> qnx-target.log 2>&1
./pipeline >> qnx-target.log 2>&1
./pipeline pulse >> qnx-target.log 2>&1
for case in reply error pulse pulse-only short-pulse trunc; do
    ./scenarios "$case" >> qnx-target.log 2>&1
done
./sensor-delete_reply > qnx-missing-reply.log 2>&1 &
task_pid=$!
trap 'kill "$task_pid" 2>/dev/null || true' EXIT HUP INT TERM
sleep 1
# Save thread states while the live process retains its channels.
pidin -p "$task_pid" threads >> qnx-missing-reply.log
kill "$task_pid"
wait "$task_pid" 2>/dev/null || true
trap - EXIT HUP INT TERM
printf '%s\n' 'Saved qnx-target.log and qnx-missing-reply.log; inspect REPLY-blocked.'
