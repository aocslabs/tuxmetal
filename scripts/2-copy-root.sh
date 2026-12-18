#!/usr/bin/env bash
# Copy the rootless-podman build root with its real owners. usage (root): 2-copy-root.sh BUILD_USER SRC_ROOT NEW_ROOT
set -euo pipefail
user=$1 src=$2 dst=$3; [[ ! -e $dst ]]; mkdir -p "$dst"
sudo -iu "$user" env XDG_RUNTIME_DIR="/run/user/$(id -u "$user")" podman unshare tar -C "$src" --one-file-system \
    --exclude='./proc/*' --exclude='./sys/*' --exclude='./dev/*' --exclude='./run/*' --xattrs --acls --numeric-owner -cf - . |
    tar -C "$dst" --xattrs --xattrs-include='*' --acls --numeric-owner -xpf -
