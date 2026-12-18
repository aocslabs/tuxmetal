#!/usr/bin/env bash
# Add Hyprland, Quickshell, the boot menu and the dual-boot safety settings to an
# extracted aarch64 root. usage (as root in WSL): customize-root.sh ROOT SOURCE_TREE
set -euo pipefail
root=$(realpath -e "$1") src=$(realpath -e "$2") kit=$(cd "$(dirname "$0")/.." && pwd)
[[ $root != / && -f $root/etc/fedora-release && -f $root/usr/bin/dnf ]]
for m in proc sys dev; do mount --rbind --make-rslave /$m "$root/$m"; done
mount -t tmpfs tmpfs "$root/run"; mount -t tmpfs tmpfs "$root/tmp"
resolv=$(readlink "$root/etc/resolv.conf" || true); rm -f "$root/etc/resolv.conf"; cp -L /etc/resolv.conf "$root/etc/resolv.conf"
cleanup() {
    rm -f "$root/etc/resolv.conf"; [[ -z $resolv ]] || ln -s "$resolv" "$root/etc/resolv.conf"
    for m in tmp run dev sys proc; do umount -R "$root/$m" || umount -Rl "$root/$m"; done
}
trap cleanup EXIT
in_root() { chroot "$root" /usr/bin/env -i HOME=/root LANG=C.UTF-8 PATH=/usr/bin:/usr/sbin "$@"; }

in_root dnf -y copr enable nett00n/hyprland
in_root dnf -y install hyprland quickshell hypridle hyprlock hyprpolkitagent xdg-desktop-portal-hyprland \
    foot wtype jq brightnessctl iio-sensor-proxy blueman NetworkManager-tui google-noto-sans-fonts wireplumber
rpm --root "$root" -q hyprland quickshell

# Boot menu is compiled for the tablet inside its own root.
mkdir "$root/tmp/bootmenu" "$root/tmp/src"; cp "$kit"/bootmenu/* "$root/tmp/bootmenu/"
mount --bind "$src" "$root/tmp/src"
in_root dnf -y install gcc-c++ cairo-devel libdrm-devel libfdisk-devel zlib-devel openssl-devel systemd-devel
in_root env HW=/tmp/src/uke-linux-hardware-support/components/uke-boot/src bash /tmp/bootmenu/build.sh
umount "$root/tmp/src"
install -Dm755 "$root/tmp/uke-bootmenu/uke-slot" "$root/usr/local/sbin/uke-slot"
install -Dm755 "$root/tmp/uke-bootmenu/uke-bootmenu" "$root/usr/local/sbin/uke-bootmenu"
install -Dm644 "$kit/bootmenu/uke-bootmenu.service" "$root/etc/systemd/system/uke-bootmenu.service"

install -Dm755 -t "$root/usr/local/bin" "$kit/hypr/uke-rotate" "$kit/hypr/uke-power-key"
install -Dm644 -t "$root/etc/skel/.config/hypr" "$kit/hypr/hyprland.lua" "$kit/hypr/hypridle.conf"
install -Dm644 "$kit/quickshell/shell.qml" "$root/etc/skel/.config/quickshell/shell.qml"
install -Dm644 /dev/stdin "$root/etc/systemd/logind.conf.d/50-uke-power.conf" <<< $'[Login]\nHandlePowerKey=ignore'

# Android owns boot_a: nothing in Linux may stage a kernel into the inactive slot,
# and versions only move when the user asks.
for u in uke-userdata-stage uke-userdata-accept uke-userdata-fallback; do ln -sfn /dev/null "$root/etc/systemd/system/$u.service"; done
for u in dnf-automatic.timer dnf5-automatic.timer packagekit-offline-update.service; do ln -sfn /dev/null "$root/etc/systemd/system/$u"; done
rm -f "$root/root/.bash_history"; in_root dnf clean all > /dev/null
echo "customized"
