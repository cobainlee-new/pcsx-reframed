/*
 * A pad that goes off and comes back while the emulator runs (frontend/libpicofe/in_sdl2gc.c), with SDL's
 * virtual joysticks (SDL 2.0.14 and newer) in place of real ones. tools/test/pad_hotplug.sh builds and runs it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <SDL.h>
#include "../../frontend/libpicofe/input.h"
#include "../../frontend/libpicofe/in_sdl2gc.h"

/* what input.c takes from the platform */
void lprintf(const char *fmt, ...) { (void)fmt; }
unsigned int plat_get_ticks_ms(void) { return SDL_GetTicks(); }
void plat_sleep_ms(int ms) { SDL_Delay(ms); }
int plat_wait_event(int *fds_hnds, int count, int timeout_ms) { (void)fds_hnds; (void)count; SDL_Delay(timeout_ms > 0 ? timeout_ms : 1); return -1; }

static int failed, count_told = -1;
static void changed(int n) { count_told = n; }
#define CHECK(what, ok) do { int r_ = (ok); printf("%s %s\n", r_ ? "ok  " : "FAIL", what); failed += !r_; } while (0)

static int device;
static int attach(void)
{
	device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
	if (device < 0) { printf("no virtual joystick: %s\n", SDL_GetError()); exit(2); }
	return SDL_JoystickGetDeviceInstanceID(device);
}
static void detach(int instance)
{
	int i;
	for (i = 0; i < SDL_NumJoysticks(); i++)
		if (SDL_JoystickGetDeviceInstanceID(i) == instance) { SDL_JoystickDetachVirtual(i); return; }
}
static void press(int instance, int down)
{
	SDL_JoystickSetVirtualButton(SDL_JoystickFromInstanceID(instance), SDL_CONTROLLER_BUTTON_A, down);
}
/* the game for a while: what its frames read */
static int play(int ms)
{
	int seen = 0, i;
	for (i = 0; i < ms; i += 20) {
		int r[IN_BINDTYPE_COUNT] = { 0 };
		in_update(r);
		seen |= r[IN_BINDTYPE_PLAYER12];
		SDL_Delay(20);
	}
	return seen;
}
/* the button, in the game: 0x4000 player 1, 0x40000000 player 2 */
static int in_game(int instance)
{
	int seen;
	if (SDL_JoystickFromInstanceID(instance) == NULL)
		return 0;	/* nobody opened it */
	press(instance, 1); seen = play(100); press(instance, 0); play(40);
	return seen;
}
/* the same in a menu */
static int in_menu(int instance)
{
	int seen = 0, i;
	for (i = 0; i < 120; i++) in_menu_wait_any(NULL, 10);
	if (SDL_JoystickFromInstanceID(instance) == NULL)
		return 0;
	press(instance, 1);
	for (i = 0; i < 10; i++) seen |= in_menu_wait_any(NULL, 10);
	press(instance, 0);
	for (i = 0; i < 10; i++) in_menu_wait_any(NULL, 10);
	return (seen & PBTN_MOK) != 0;
}

int main(void)
{
	static const struct in_default_bind binds[] = {
		{ SDL2GC_BTN_CROSS, IN_BINDTYPE_PLAYER12, 14 }, { SDL2GC_BTN_PS, IN_BINDTYPE_EMU, 1 }, { 0, 0, 0 } };
	static const struct in_pdata pdata = { .defbinds = binds };
	int a, b, i;

	setvbuf(stdout, NULL, _IONBF, 0);	/* what it got to, should it crash */

	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	SDL_Init(SDL_INIT_VIDEO);
	in_init();
	in_sdl2gc_init(&pdata, NULL, changed);
	a = attach();
	in_probe();
	CHECK("a pad at the start plays", in_game(a) == 0x4000);

	detach(a); play(2500);
	CHECK("the only pad went off: told", count_told == 0 && in_sdl2gc_dev_id(1) == -1);
	a = attach(); play(2500);
	CHECK("the only pad came back: it plays", count_told == 1 && in_game(a) == 0x4000);
	CHECK("... and works in the menu", in_menu(a));

	detach(a); for (i = 0; i < 250; i++) in_menu_wait_any(NULL, 10);
	a = attach();
	CHECK("off and on in the menu: it works there", in_menu(a));
	CHECK("... and plays", in_game(a) == 0x4000);

	play(1100); detach(a); a = attach(); play(1500);
	CHECK("off and on between two checks", in_game(a) == 0x4000);

	b = attach(); play(1500);
	CHECK("a second pad is player 2", count_told == 2 && in_game(b) == 0x40000000);
	SDL_JoystickSetVirtualButton(SDL_JoystickFromInstanceID(b), SDL_CONTROLLER_BUTTON_GUIDE, 1);
	play(100);	/* player 2 opens the menu, then goes off */
	detach(b); 
	CHECK("the pad that opened the menu went off: the other one drives it", in_menu(a));
	b = attach(); play(1500);
	CHECK("both play again", in_game(a) == 0x4000 && in_game(b) == 0x40000000);
	detach(a); detach(b); play(1500);
	b = attach(); play(1500);
	CHECK("both off, one back: player 1", in_game(b) == 0x4000);
	for (i = 0; i < 6; i++) { detach(b); play(1100); b = attach(); play(1100); }
	CHECK("six times more", in_game(b) == 0x4000);
	printf("%d failed\n", failed);
	return failed != 0;
}
