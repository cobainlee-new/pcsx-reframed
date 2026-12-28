# Changes in pcsx-reframed

pcsx-reframed starts from [pcsx-abnxt](https://github.com/autobleem2/pcsx-abnxt) at `v2.0.0-alpha1.1`. These are all the
changes since then, by Cobain Lee. Each changed file says so in its first lines.

## 1.0

| Date | Change | Files |
|---|---|---|
| 2026-12-20 | Controllers tab: the left stick as D-Pad, vibration with its strength, the Custom controller | `frontend/ab/ab_pads.*` (new), `ab_menu.c`, `lang/`, `frontend/menu.c`, `plugin_lib.c`, `plat_autobleem.c`, `CMakeLists.txt`, `Makefile` |
| 2026-12-20 | A cancelled seek of the disc drive ends: Resident Evil 3's black screen. Ported from Calyps0man's pcsx_rearmed_for_ps3 | `libpcsxcore/cdrom.c` |
| 2026-12-20 | A controller that connects during a game no longer crashes the emulator | `frontend/libpicofe/in_sdl2gc.c` |
| 2026-12-26, 27 | Overlays: a PNG over the game, chosen per game in a window with a preview | `frontend/ab/ab_overlay.*`, `frontend/ab/overlays/`, `tools/make_overlays.py` (new), `ab_menu.c`, `ab_ui.*`, `lang/`, `frontend/menu.c`, `plat_autobleem.c`, `CMakeLists.txt`, `Makefile` |
| 2026-12-27 | ROM hacks made on old emulators get a CPU like theirs: Yu-Gi-Oh! The Last Memories, Forbidden Memories Remaster. The original games keep the accurate one | `libpcsxcore/database.*`, `misc.c`, `psxcommon.h`, `psxinterpreter.c`, `new_dynarec/` |
| 2026-12-27 | A controller switched off and on during a game works again, in the game and in AutoBleem's menu after it | `frontend/libpicofe/in_sdl2gc.c`, `frontend/main.c`, `frontend/ab/ab_padback.h`, `tools/test/` (new) |
| 2026-12-28 | The name, the art behind the menu, About | `frontend/ab/ab_fork.h`, `frontend/ab/art/` (new), `ab_menu.c`, `skin/`, `frontend/main.c`, `CMakeLists.txt`, `tools/make_packages.sh` |
| 2026-12-28 | The screen shown while a game is left has an art of its own, without the empty hint bar | `frontend/ab/ab_menu.c`, `ab_ui.*`, `art/`, `skin/`, `docs/skin.md` |
| 2026-12-28 | libpicofe is part of this repository. It was a submodule: autobleem/libpicofe at `04510ed` | `frontend/libpicofe/` |
| 2026-12-28 | AutoBleem's build workflow and the libretro one are not kept | `.github/` |
