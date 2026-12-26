#!/usr/bin/env bash
# Read-only backup of every partition except super, userdata and rawdump.
# Needs rooted Android over USB. Unique to this tablet: never share the output.
set -euo pipefail
export MSYS_NO_PATHCONV=1
out=${1:?usage: backup.sh NEW_DIR}; [[ ! -e $out ]] || { echo "$out exists already: give a new folder" >&2; exit 1; }; mkdir -p "$out"
root() { adb shell "su -c '$1'" | tr -d '\r'; }
[[ $(root 'id -u') == 0 ]] || { echo 'No root: allow superuser access for "Shell" in Magisk' >&2; exit 1; }
[[ $(root 'getprop ro.product.device') == uke ]] || { echo 'This is not a Xiaomi Pad 7 (uke)' >&2; exit 1; }
root 'cat /proc/partitions; ls -l /dev/block/by-name; getprop ro.boot.slot_suffix' > "$out/layout.txt"
root 'cat /sys/block/sda/device/vendor /sys/block/sda/device/model; cat /proc/cmdline /proc/bootconfig' > "$out/hardware.txt"
bytes=$(root 'blockdev --getsize64 /dev/block/sda'); echo "$bytes" > "$out/sda.bytes"
pull() { # NAME DEVICE SKIP COUNT (4 KiB blocks)
    local cmd="dd if=/dev/block/$2 bs=4096 skip=$3 count=$4 2>/dev/null"
    adb exec-out "su -c '$cmd'" > "$out/$1"
    [[ $(stat -c %s "$out/$1") == $(($4 * 4096)) ]] || { echo "SHORT $1"; return 1; }
    [[ ${5-} == live || $(sha256sum < "$out/$1" | cut -d' ' -f1) == $(root "$cmd | sha256sum" | cut -d' ' -f1) ]] || { echo "MISMATCH $1"; return 1; }
    echo "ok $1"
}
pull sda-head.bin sda 0 6
pull sda-tail.bin sda $((bytes / 4096 - 5)) 5
# Mounted partitions (metadata, persist) can change between two reads.
pull sda-before-super.bin sda 0 208896 live
for d in sdb sdc sdd sde sdf; do
    pull "$d.bin" "$d" 0 $(($(root "blockdev --getsize64 /dev/block/$d") / 4096)) live
done
(cd "$out" && sha256sum -- *.bin > SHA256SUMS); du -sh "$out"
