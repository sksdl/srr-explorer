#!/usr/bin/env python3
"""Add the QNX 8.0 target smoke result to evidence/qnx-build-status.json.

Reads evidence/qnx-target.log and evidence/qnx-missing-reply.log, which are
copied from the QNX console after qnx/run-smoke.sh (see qnx/README.md).
"""
import json
from pathlib import Path

EVIDENCE = Path(__file__).resolve().parent.parent / 'evidence'
target = (EVIDENCE / 'qnx-target.log').read_text().splitlines()
pidin = (EVIDENCE / 'qnx-missing-reply.log').read_text().splitlines()
runs = [l for l in target if l.startswith('NATIVE_QNX8')]
completed = [l for l in runs if l.endswith('completed') and 'failed=0' in l]
blocked = [l.split() for l in pidin if ' REPLY ' in f' {l} ']
status_path = EVIDENCE / 'qnx-build-status.json'
status = json.loads(status_path.read_text())
status['target'] = {
    'uname': target[0] if target else '',
    'machine': 'QEMU 6.2 x86_64, TCG (no KVM), image from mkqnximage --type=qemu --arch=x86_64',
    'normal_runs': len(runs), 'normal_runs_completed': len(completed),
    'delete_reply_reply_blocked_threads': [
        {'pid': b[0], 'tid': b[1], 'name': b[2], 'state': 'REPLY', 'blocked_on': b[-1]}
        for b in blocked],
    'logs': ['evidence/qnx-target.log', 'evidence/qnx-missing-reply.log',
             'evidence/qnx-qemu-session.log'],
}
status['target_run'] = bool(runs) and len(completed) == len(runs) and bool(blocked)
status_path.write_text(json.dumps(status, indent=2) + '\n')
print('target smoke:', len(completed), '/', len(runs), 'completed;',
      len(blocked), 'REPLY-blocked thread(s) in delete_reply')
