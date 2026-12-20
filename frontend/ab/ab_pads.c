/*
 * The Controllers tab's extras, per port - see ab_pads.h.
 *
 * The left stick as a D-Pad is done here, per port, on the stick values update_analogs() leaves in
 * in_analog_left[] (already in port order, pad_order's swap included), rather than with libpicofe's
 * IN_CFG_ANALOG_MAP_ULDR: that one is per input device, not per port, is switched on and off by every menu
 * entry and exit (plat_autobleem.c), and in_sdl2gc - the console's pad driver - does not look at it.
 *
 * Directions: eight 45-degree sectors around the centre (four straight, four diagonals - a diagonal is two
 * D-Pad keys, never two opposite ones), outside a round dead zone. Two hysteresis bands keep a stick
 * resting on an edge from flickering: the dead zone lets go at a smaller radius than it catches, and a
 * sector holds on for a few degrees past its own edge. Fixed values (the owner's call, 2026-12-19: no menu
 * rows for them).
 *
 * (C) AutoBleem team, 2026
 *
 * This work is licensed under the terms of the GNU GPLv2 or later.
 * See the COPYING file in the top-level directory.
 */
#include <math.h>

#include "ab_pads.h"
#include "../plugin_lib.h"

#define AB_DPAD_CATCH  51	/* the stick catches a direction past 40 % of its 127 */
#define AB_DPAD_LETGO  38	/* ...and lets it go under 30 % */
#define AB_DPAD_HOLD   6.0f	/* degrees a sector keeps past its 22.5-degree edge */

int ab_pad_dpad[2];
int ab_pad_vib[2];
int ab_pad_vib_strength[2];

static int ab_pad_type[2];			/* in_type_sel1/2, as menu_sync_config applied them */
static int ab_pad_sector[2] = { -1, -1 };	/* the direction held, 0 = right counter-clockwise; -1 none */

/* sector -> D-Pad keys: right, up-right, up, up-left, left, down-left, down, down-right */
static const unsigned short ab_sector_keys[8] = {
	1 << DKEY_RIGHT,
	(1 << DKEY_UP) | (1 << DKEY_RIGHT),
	1 << DKEY_UP,
	(1 << DKEY_UP) | (1 << DKEY_LEFT),
	1 << DKEY_LEFT,
	(1 << DKEY_DOWN) | (1 << DKEY_LEFT),
	1 << DKEY_DOWN,
	(1 << DKEY_DOWN) | (1 << DKEY_RIGHT),
};

void ab_pads_defaults(void)
{
	int i;

	for (i = 0; i < 2; i++) {
		ab_pad_dpad[i] = 0;
		ab_pad_vib[i] = -1;
		ab_pad_vib_strength[i] = 100;
	}
}

void ab_pads_sync(int sel1, int sel2)
{
	ab_pad_type[0] = sel1;
	ab_pad_type[1] = sel2;
	ab_pad_sector[0] = ab_pad_sector[1] = -1;
}

void ab_pads_resolve(void)
{
	int i;

	for (i = 0; i < 2; i++) {
		if (ab_pad_vib[i] < 0 || ab_pad_vib[i] > 1)
			ab_pad_vib[i] = in_enable_vibration ? 1 : 0;
		if (ab_pad_dpad[i] != 0)
			ab_pad_dpad[i] = 1;
		if (ab_pad_vib_strength[i] < 0)
			ab_pad_vib_strength[i] = 0;
		else if (ab_pad_vib_strength[i] > 100)
			ab_pad_vib_strength[i] = 100;	/* also a hand-written decimal "100": the cfg is read as hex */
	}
}

static int ab_pad_stick_is_dpad(int port)
{
	return ab_pad_type[port] == AB_PAD_TYPE_CUSTOM
		|| (ab_pad_type[port] == AB_PAD_TYPE_STANDARD && ab_pad_dpad[port]);
}

int ab_pads_want_analogs(void)
{
	return ab_pad_stick_is_dpad(0) || ab_pad_stick_is_dpad(1);
}

void ab_pads_apply(void)
{
	int port;

	for (port = 0; port < 2; port++) {
		int dx, dy, r2, catch_r, s;
		float a, d;

		if (!ab_pad_stick_is_dpad(port)) {
			ab_pad_sector[port] = -1;
			continue;
		}
		dx = in_analog_left[port][0] - 127;
		dy = in_analog_left[port][1] - 127;	/* the PlayStation's 0 is up */
		r2 = dx * dx + dy * dy;
		catch_r = ab_pad_sector[port] < 0 ? AB_DPAD_CATCH : AB_DPAD_LETGO;
		if (r2 < catch_r * catch_r) {
			ab_pad_sector[port] = -1;
		} else {
			a = atan2f((float)-dy, (float)dx) * (180.0f / 3.14159265f);
			if (a < 0.0f)
				a += 360.0f;
			s = (int)((a + 22.5f) / 45.0f) & 7;
			if (ab_pad_sector[port] >= 0 && s != ab_pad_sector[port]) {
				d = fabsf(a - ab_pad_sector[port] * 45.0f);
				if (d > 180.0f)
					d = 360.0f - d;
				if (d <= 22.5f + AB_DPAD_HOLD)
					s = ab_pad_sector[port];
			}
			ab_pad_sector[port] = s;
		}
		if (ab_pad_sector[port] >= 0)
			in_keystate[port] |= ab_sector_keys[ab_pad_sector[port]];
		if (ab_pad_type[port] == AB_PAD_TYPE_CUSTOM) {
			/* only a D-Pad: the game sees the left stick at rest, never both at once */
			in_analog_left[port][0] = 127;
			in_analog_left[port][1] = 127;
		}
	}
}

int ab_pad_rumble(int port, int *low, int *high)
{
	int on, s;

	if (port < 0 || port > 1)
		return 0;
	if (ab_pad_type[port] == AB_PAD_TYPE_CUSTOM)
		on = 1;
	else if (ab_pad_type[port] == AB_PAD_TYPE_ANALOG)
		on = ab_pad_vib[port] < 0 ? in_enable_vibration : ab_pad_vib[port];
	else
		on = 0;
	if (!on)
		return 0;
	s = ab_pad_vib_strength[port];
	if (s < 0)
		s = 0;	/* 0 %: the motors are sent a stop */
	else if (s > 100)
		s = 100;
	*low = *low * s / 100;
	*high = *high * s / 100;
	return 1;
}
