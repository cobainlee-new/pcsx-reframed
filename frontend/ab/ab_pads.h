/*
 * The Controllers tab's extras, per port: the left stick as a D-Pad (Standard), vibration and its strength
 * (Analog), and the "Custom" controller - a DualShock whose left stick is only a D-Pad and whose vibration
 * is always on (its strength still applies). The menu rows are ab_menu.c's; the hooks are in menu.c
 * (config keys, defaults, the type list), plugin_lib.c (update_input) and plat_autobleem.c (the rumble).
 *
 * (C) AutoBleem team, 2026
 *
 * This work is licensed under the terms of the GNU GPLv2 or later.
 * See the COPYING file in the top-level directory.
 */
#ifndef PCSXAB_AB_PADS_H
#define PCSXAB_AB_PADS_H

/* in_type_sel1/2's values (menu.c's men_in_type_sel): Custom is appended after "None" so every cfg written
 * before it keeps its meaning */
#define AB_PAD_TYPE_STANDARD 0
#define AB_PAD_TYPE_ANALOG   1
#define AB_PAD_TYPE_CUSTOM   5

/* the pcsx.custom.cfg keys (menu.c's config table): in_dpad_emu1/2, in_vibration1/2, in_vib_strength1/2 */
extern int ab_pad_dpad[2];		/* Standard: the left stick drives the D-Pad (0/1) */
extern int ab_pad_vib[2];		/* Analog: vibration (0/1); -1 = no key yet, in_enable_vibration decides */
extern int ab_pad_vib_strength[2];	/* Analog and Custom: 0..100 % of what the game asks */

/* menu_set_defconfig: the values a cfg without the keys gets */
void ab_pads_defaults(void);
/* menu_sync_config: the two ports' in_type_sel values as they were applied */
void ab_pads_sync(int sel1, int sel2);
/* the menu, before it shows the rows: an unset vibration takes in_enable_vibration, the strength in range */
void ab_pads_resolve(void);
/* update_input: the sticks are to be read although no port is an analog pad (a Standard D-Pad stick) */
int ab_pads_want_analogs(void);
/* update_input, after the buttons are in in_keystate[]: the stick's direction OR'd into the D-Pad, and
 * Custom's left stick reported centred */
void ab_pads_apply(void);
/* plat_trigger_vibrate: 0 = this port does not rumble; else *low and *high scaled by its strength */
int ab_pad_rumble(int port, int *low, int *high);

#endif
