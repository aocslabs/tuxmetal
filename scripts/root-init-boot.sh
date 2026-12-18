#!/usr/bin/env bash
# Patch the ROM's own init_boot.img with Magisk on an x86_64 Linux PC.
# usage: root-init-boot.sh Magisk.apk init_boot.img OUT.img     (tested: Magisk v31.1)
set -euo pipefail
apk=$(realpath "$1") img=$(realpath "$2") out=$(realpath -m "$3")
w=$(mktemp -d); trap 'rm -rf "$w"' EXIT; cd "$w"; python3 -I -m zipfile -e "$apk" x; mkdir w bin
cp x/assets/{boot_patch.sh,util_functions.sh} w; cp x/lib/x86_64/libmagiskboot.so w/magiskboot
for f in magiskinit magisk init-ld; do cp "x/lib/arm64-v8a/lib$f.so" "w/$f"; done
chmod 755 w/*; cp "$img" w/init_boot.img; printf '#!/bin/sh\nexit 0\n' > bin/getprop; chmod 755 bin/getprop; cd w
env -i PATH="$w/bin:/usr/bin:/bin" BOOTMODE=false KEEPVERITY=true KEEPFORCEENCRYPT=true PATCHVBMETAFLAG=false \
    RECOVERYMODE=false LEGACYSAR=false bash ./boot_patch.sh init_boot.img
cp new-boot.img "$out"
