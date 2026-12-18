#!/usr/bin/env bash
# Take linux.img (cmdline senemos.root=linux) from the kernel core RPM and add the AVB
# footer the stock Pad 7 vbmeta demands. usage: boot-image.sh KERNEL_CORE.rpm UKE_LINUX_DIR testkey_rsa4096.pem OUT.img
# The key is AOSP's public test key: external/avb/test/data/testkey_rsa4096.pem
set -euo pipefail
rpm=$(realpath "$1") src=$(realpath "$2") key=$(realpath "$3") out=$(realpath -m "$4")
w=$(mktemp -d); trap 'rm -rf "$w"' EXIT; cd "$w"; rpm2cpio "$rpm" | cpio -idm --quiet '*/kernel-updates/*/linux.img'
img=$(find . -name linux.img); [[ -n $img ]]
bash "$src/uke-fedora-builder/src/image/sign-fastboot-boot.sh" "$img" "$(sha256sum < "$img" | cut -d' ' -f1)" "$out" "$key"
