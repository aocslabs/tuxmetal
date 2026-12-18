#!/system/bin/sh
# Linux lives in slot B (index 1). Only act when Android really runs from A and
# is marked successful, otherwise the bootloader's fallback must stay intact.
MODDIR=${0%/*}
log() { echo "$(date '+%F %T') $*" >> "$MODDIR/log.txt"; }
[ "$(getprop ro.boot.slot_suffix)" = _a ] || exit 0
until [ "$(getprop sys.boot_completed)" = 1 ]; do sleep 2; done
: > "$MODDIR/log.txt"
# Let update_verifier and other boot work settle before touching the slots.
sleep 10
[ "$("$MODDIR/bootctl" get-current-slot)" = 0 ] || { log "bukan slot A, dibatalkan"; exit 1; }
"$MODDIR/bootctl" mark-boot-successful || { log "gagal menandai slot A"; exit 1; }
"$MODDIR/bootctl" set-active-boot-slot 1; log "set-active-boot-slot 1 rc=$?"
