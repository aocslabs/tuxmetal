#!/usr/bin/env bash
# Build the Fedora aarch64 base with the uke-linux project (Fedora WSL2/host, user with subuids + sudo).
# Only <out>/image-*/root and artifacts/kernel/ are used afterwards, so the long
# final audit may be stopped once "fstab-generated" checks have passed.
set -euo pipefail
lock=$(cd "$(dirname "$0")/.." && pwd)/sources.lock
dir=${1:-$HOME/uke-linux}
[[ -d $dir ]] || git clone https://github.com/MCC45TR/uke-linux "$dir"
cd "$dir"; git checkout "$(awk '$1=="uke-linux"{print $3}' "$lock")"; git submodule update --init --recursive
exec ./ukelinux.sh --build image --mode multiboot --filesystem ext4 --desktop kde --channel unstable --linux-size 16384 --yes
