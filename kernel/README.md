# Kernel modules for a CD/DVD drive

A real disc in a USB drive needs two things that AutoBleem's kernel 4.4.22 of 2026-10-11 does not have. AutoBleem loads them from
the stick at every start of the console; nothing is flashed.

| File on the stick | What it is |
|---|---|
| `Autobleem/lib/modules/cd/sg.ko` | the kernel's own driver for sending commands to a drive (`drivers/scsi/sg.c`, unchanged) |
| `Autobleem/lib/modules/ab_cd_pio.ko` | `ab_cd_pio.c`: a drive on the rear port reads by PIO |

Without the second one a drive on the rear port, where the power goes in, gets stuck at the first sector and is reset every 13 seconds:
AutoBleem shows "Reading the disc..." and nothing more. The port's DMA hangs when a long read ends in a short packet, as a raw sector
of 2352 bytes does. The front ports do not need it. AutoBleem's newer kernels send such a drive's transfers by PIO on their own (psc-kernel
`5346766b`, `7ff99d52`), and have `sg` too.

They are for that one kernel: `uname -v` says `#1 SMP PREEMPT Sun Oct 11 01:04:18 UTC 2026`. `ab_cd_pio.ko` refuses any other.
`build.sh` says how to build them. The sources of the kernel are at https://github.com/autobleem2/psc-kernel (`aa7fc1057`);
`config.console` is the console's configuration, from https://github.com/autobleem2/psc-kernel-payload (`e5389e4`).

Tried on a console on 2026-12-28: an ASUS SDRW-08D2S-U in a hub on the rear port, with the stick, Bluetooth and Wi-Fi in the same
hub. A game was played from its disc and copied, and all 248015 sectors of the copy were right.
