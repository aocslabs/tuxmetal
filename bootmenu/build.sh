#!/bin/bash
# Usage: build.sh [prefix]   needs: gcc-c++ cairo-devel libdrm-devel libfdisk-devel zlib-devel openssl-devel systemd-devel
# shellcheck disable=SC2046  # pkg-config flags must split
set -e
cd "$(dirname "$0")"; B=${1:-/tmp/uke-bootmenu}; mkdir -p "$B"
HW=${HW:-/home/builder/uke-linux/uke-linux-hardware-support/components/uke-boot/src}
g++ -std=c++20 -O2 -Wall -Wextra uke-bootmenu.cpp -o "$B/uke-bootmenu" $(pkg-config --cflags --libs cairo libdrm)
g++ -std=c++20 -O2 -Wall -Wextra -Wno-unused-function -I"$HW" uke-slot.cpp -o "$B/uke-slot" $(pkg-config --cflags --libs fdisk zlib openssl libsystemd)
"$B/uke-bootmenu" --self-test
