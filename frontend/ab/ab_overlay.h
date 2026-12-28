/*
 * The overlay: a PNG over the game (a bezel at the sides of a 4:3 picture, a vignette...), set per game in the
 * menu's Picture tab: "Overlay" on/off, "Overlay image" which one (Cross: a window of them, a page at a
 * time, with a preview), "Overlay intensity".
 *
 * The images are the .png files of the stick's Overlays folder, beside Games, for every game. Not inside Games:
 * AutoBleem takes any .png in a game's folder for a cover, and its "Flush covers" deletes every picture under
 * Games. 16:9 with a transparent middle - 1280x720 is the console's screen, any other size is scaled to the
 * whole screen.
 *
 * The image is read when it is first drawn and again only when the choice, the intensity or the screen's
 * size changes; the intensity is worked into its alpha then, so a frame costs one blended copy, like the
 * scanlines. Drawn by plat_autobleem.c over the scanlines and under the HUD; never in the menu, and not in
 * the picture a save keeps (that is the game's own frame).
 *
 * (C) AutoBleem team, 2026
 *
 * This work is licensed under the terms of the GNU GPLv2 or later.
 * See the COPYING file in the top-level directory.
 */
#ifndef PCSXAB_AB_OVERLAY_H
#define PCSXAB_AB_OVERLAY_H

#define AB_OVERLAY_NONE "none"
#define AB_OVERLAY_MAX  2000	/* the images the menu lists */

/* pcsx.custom.cfg's (and AB_OVERLAY_CFG's) "ab_ovl_on" (0/1), "ab_overlay" (the file's name with its .png, or "none": not chosen yet)
 * and "ab_ovl_level" (0..100) */
extern int ab_overlay_enabled;
extern char ab_overlay[256];
extern int ab_overlay_level;

void ab_overlay_defaults(void);
/* whether an image was ever chosen */
int ab_overlay_chosen(void);
/* whether there is something to draw */
int ab_overlay_on(void);
/* ab_overlay_level inside 0..100 (a hand-written config: the keys are hex) */
int ab_overlay_level_get(void);

/* reads the folder; the number of images, sorted by name */
int ab_overlay_scan(void);
/* image i's file name, and the name the menu shows (no .png, a long one cut) */
const char *ab_overlay_file(int i);
const char *ab_overlay_label(int i);

/* the chosen image at w x h, ARGB8888 with the intensity in its alpha, malloc()ed; NULL (with a line in the
 * log) when it cannot be read */
unsigned int *ab_overlay_load(int w, int h);
/* any image of the folder, at `level` percent (the menu's window of images) */
unsigned int *ab_overlay_load_file(const char *file, int w, int h, int level);

/* G-Drive Downloader's choice for this game: `path` is .pcsx/pcsx.overlay.cfg, the three keys as in
 * pcsx.custom.cfg. Read before that one, which has the last word (ab_config.h) */
#define AB_OVERLAY_CFG "pcsx.overlay.cfg"
void ab_overlay_config(const char *path);

#endif
