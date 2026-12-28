#!/bin/bash
# Builds the two kernel modules for a CD/DVD drive (README.md) for the console's kernel, 4.4.22 of 2026-10-11 (psc-kernel aa7fc1057 with the
# config of psc-kernel-payload e5389e4). In the image ghcr.io/autobleem2/autobleem-build (and flex, bison, bc, libssl-dev):
#
#   SRC=<psc-kernel at aa7fc1057>  B=<an empty folder>  bash build.sh        -> sg.ko and ab_cd_pio.ko in $B/out
#
# config.console is that config, cd.fragment turns sg (and sr_mod, cdrom) on as modules. sg.ko is the kernel's own
# drivers/scsi/sg.c, unchanged. One module after the other: at the same time they disturb each other in modpost.
# The source has a file aux.c, which Windows cannot have: check it out on Linux.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); X=${X:-/opt/psc/bin/armv8-sony-linux-gnueabihf-}
M() { make -C "$SRC" O="$B/build" ARCH=arm CROSS_COMPILE=$X LOCALVERSION= "$@"; }
mkdir -p "$B/build" "$B/pio" "$B/out"; cp -r "$SRC/initramfs" "$B/build/" 2>/dev/null || true
cat "$here/config.console" "$here/cd.fragment" > "$B/build/.config"
M olddefconfig; M -j"$(nproc)" modules_prepare
M drivers/scsi/sg.ko
cp "$here/ab_cd_pio.c" "$here/Kbuild" "$B/pio/"; M M="$B/pio" modules
for f in "$B/build/drivers/scsi/sg.ko" "$B/pio/ab_cd_pio.ko"; do ${X}strip --strip-debug -o "$B/out/$(basename $f)" $f; strings "$B/out/$(basename $f)" | grep ^vermagic; done
