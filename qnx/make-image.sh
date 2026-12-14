#!/bin/bash
# Build a QNX 8.0 x86_64 QEMU image that contains the qcc-built test binaries.
# Run after `python3 qnx/check-build.py` on a Linux x86_64 host with a licensed
# QNX SDP 8.0 (source qnxsdp-env.sh first). Usage: qnx/make-image.sh <vm-dir>
set -eu
here=$(cd "$(dirname "$0")" && pwd)
vm=${1:?vm dir}
mkdir -p "$vm/local/snippets"
sed "s#=\.\./#=$(dirname "$here")/#" "$here/data_files.custom" > "$vm/local/snippets/data_files.custom"
cd "$vm"
mkqnximage --type=qemu --arch=x86_64 --noprompt --graphics=no --ssh-ident=none --build
