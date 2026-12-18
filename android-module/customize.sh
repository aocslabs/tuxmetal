[ "$(getprop ro.product.device)" = uke ] || abort "! Hanya untuk Xiaomi Pad 7 (uke)"
set_perm "$MODPATH/bootctl" 0 0 0755
