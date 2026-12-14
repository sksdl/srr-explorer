#!/usr/bin/env python3
"""Record a real qcc build or an explicit unavailable-tool result."""
import argparse
import json
from pathlib import Path
import platform
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
EVIDENCE = HERE.parent / 'evidence'
parser = argparse.ArgumentParser()
parser.add_argument('--variant', default='gcc_ntox86_64')
args = parser.parse_args()
qcc = shutil.which('qcc')
result = {'sdk': 'QNX SDP 8.0', 'variant': args.variant,
          'compiler_found': bool(qcc), 'build_status': 'not_run',
          'build_host': f'{platform.system()} {platform.machine()}'}
if qcc:
    ver = subprocess.run([qcc, f'-V{args.variant}', '--version'],
                         capture_output=True, text=True)
    result['qcc_version'] = ' '.join((ver.stdout + ver.stderr).split())
    run = subprocess.run(['make', '-C', str(HERE), f'VARIANT={args.variant}',
                          'clean', 'all', 'mutants'], capture_output=True, text=True)
    (EVIDENCE / 'qnx-build.log').write_text(run.stdout + run.stderr)
    result.update(build_status='passed' if run.returncode == 0 else 'failed',
                  exit_code=run.returncode,
                  binaries=sorted(p.name for p in (HERE.parent / 'build/qnx').glob('*')
                                  if p.is_file()))
else:
    result['reason'] = 'qcc unavailable; licensed SDP 8.0 environment required'
status = EVIDENCE / 'qnx-build-status.json'
old = json.loads(status.read_text()) if status.exists() else {}
if 'target' in old:
    result['target'] = old['target']
status.write_text(json.dumps(result, indent=2) + '\n')
print('QNX 8.0 native build:', result['build_status'])
raise SystemExit(0 if result['build_status'] == 'passed' else 2)
