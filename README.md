# pcsx-reframed

A PS1 emulator for [AutoBleem 2](https://github.com/autobleem2) on the PlayStation Classic: a fork of the AutoBleem team's
[pcsx-abnxt](https://github.com/autobleem2/pcsx-abnxt), which is built on [PCSX-ReARMed](https://github.com/notaz/pcsx_rearmed).

![An overlay around a game](docs/pictures/overlay.png)

| | | |
|---|---|---|
| ![The list of overlays](docs/pictures/overlays.png) | ![The Controllers tab](docs/pictures/controllers.png) | ![Loading a real disc](docs/pictures/disc.png) |

*The game and the overlays in the pictures are made up.*

## What it adds

- **Overlays**: a PNG over the game, like a frame at its sides. Chosen for each game from a list with a preview, with its
  intensity. [G-Drive Downloader](https://github.com/cobainlee-new/g-drive-downloader) can bring them from your Google Drive
- **Controllers tab**: the left stick as D-Pad, vibration with its strength, and a Custom controller that has both
- **Real discs**: a PS1 disc in a USB CD/DVD drive plays, with a new try for a sector that could not be read. See
  [Real discs](#real-discs)
- **Resident Evil 3** no longer stays black when an item is picked up
- **Yu-Gi-Oh! The Last Memories** and **Forbidden Memories Remaster** (ROM hacks) get past the black screen before a duel
- **A second controller** that connects during a game no longer crashes the emulator, and one that is switched off and on
  works again

[CHANGES.md](CHANGES.md) has the details. Everything else is as in pcsx-abnxt, your saves and settings too.

## Install

You need AutoBleem 2 (made with alpha 1.1).

1. On the USB stick, make a copy of the folder `Autobleem/bin/emunxt`. It is your way back.
2. Unpack `pcsx-reframed-1.1.zip` from the [releases](https://github.com/cobainlee-new/pcsx-reframed/releases) and copy its
   folder `emunxt` into `Autobleem/bin` on the stick. Replace the files when asked.
3. In AutoBleem's Options, "PS1 emulator" has to be `pcsx-abnxt`. AutoBleem knows this folder by that name.

For overlays, put PNG files (1280x720, transparent in the middle) in a folder `Overlays` at the root of the stick. Then press
Home in a game: Picture, Overlay image.

### Real discs

You need an AutoBleem 2 that has the disc screen (its builds since October 2026) with AutoBleem's kernel 4.4.22 of 2026-10-11, and a USB
CD/DVD drive.

1. Unpack `pcsx-reframed-1.1-disc-drive.zip` and copy its folder `Autobleem` to the root of the stick. It adds two kernel
   modules ([kernel/README.md](kernel/README.md)); nothing is written to the console.
2. Unplug the console's power cable for 10 seconds and plug it in again. The button only suspends the console.
3. Connect the drive and put a disc in. AutoBleem shows it: Cross plays it, Square copies it to your games.

If the drive does not spin or goes away, it needs more power: use a USB hub with its own supply. To undo it, delete
`Autobleem/lib/modules/cd/sg.ko` and `Autobleem/lib/modules/ab_cd_pio.ko`. Tried with one drive so far, an ASUS SDRW-08D2S-U on the
rear port; changing discs in a game only with a simulated one.

There are no games and no BIOS in it.

## Build

With Docker, in the image AutoBleem is built in:

```bash
git clone --recursive https://github.com/cobainlee-new/pcsx-reframed.git
cd pcsx-reframed
docker run --rm -v "$PWD:/src" -w /src -e AB_NO_SCCACHE=1 ghcr.io/autobleem2/autobleem-build:latest ci/build.sh psc
```

The emulator is then in `build_psc/dist`. `ci/build.sh` also builds for the Raspberry Pi and for PCs, as in pcsx-abnxt;
pcsx-reframed is only made for the PlayStation Classic and only tried there.

## Credits

- [PCSX-ReARMed](https://github.com/notaz/pcsx_rearmed) by notaz, with Ari64's recompiler and Exophase's NEON GPU, and the
  PCSX, PCSX-df and PCSX-Reloaded teams before it: [AUTHORS](AUTHORS)
- [pcsx-abnxt](https://github.com/autobleem2/pcsx-abnxt) and its menu by screemer and the AutoBleem team
- The Resident Evil 3 fix comes from Calyps0man's [pcsx_rearmed_for_ps3](https://github.com/Calyps0man/pcsx_rearmed_for_ps3)

Contributors to pcsx-reframed:

- [Cobain Lee](https://github.com/cobainlee-new)
- [Claude](https://github.com/claude), the AI by Anthropic

## License

GNU General Public License, version 2: [COPYING](COPYING). The parts under other licences say so in their files.

Not made or endorsed by Sony, notaz or the AutoBleem team. Please report problems with it here, not to them.
