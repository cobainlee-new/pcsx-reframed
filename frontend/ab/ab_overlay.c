/*
 * The overlay's images and settings - see ab_overlay.h.
 *
 * (C) AutoBleem team, 2026
 *
 * This work is licensed under the terms of the GNU GPLv2 or later.
 * See the COPYING file in the top-level directory.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>

#include "../../libpcsxcore/psxcommon.h"
#include "ab_overlay.h"
#include "ab_ui.h"

#define LABEL_CHARS 16	/* what fits the menu's row next to its name */

int ab_overlay_enabled;
char ab_overlay[256] = AB_OVERLAY_NONE;
int ab_overlay_level = 100;

static char *files[AB_OVERLAY_MAX];
static char labels[AB_OVERLAY_MAX][LABEL_CHARS * 4 + 4];
static int files_n;

void ab_overlay_defaults(void)
{
	ab_overlay_enabled = 0;
	strcpy(ab_overlay, AB_OVERLAY_NONE);
	ab_overlay_level = 100;
}

int ab_overlay_level_get(void)
{
	return ab_overlay_level < 0 ? 0 : ab_overlay_level > 100 ? 100 : ab_overlay_level;
}

int ab_overlay_chosen(void)
{
	return ab_overlay[0] != 0 && strcmp(ab_overlay, AB_OVERLAY_NONE) != 0;
}

int ab_overlay_on(void)
{
	return ab_overlay_enabled && ab_overlay_chosen() && ab_overlay_level_get() > 0;
}

/* The folder: overlays/ in the run directory when something puts it there (a development run), else the
 * stick's Overlays. That one is reached through skin/, which every launch script links to
 * <stick>/Autobleem/bin/emunxt/skin: a ".." after a link is the one of the folder it leads to, so the stick
 * is found wherever it is mounted and with launchers that know nothing of overlays. */
static DIR *folder_open(char *path, size_t size)
{
	static const char *const dirs[] = { "overlays", "skin/../../../../Overlays" };
	DIR *d = NULL;
	size_t i;

	for (i = 0; d == NULL && i < sizeof(dirs) / sizeof(dirs[0]); i++) {
		snprintf(path, size, "%s", dirs[i]);
		d = opendir(path);
	}
	return d;
}

static int is_png(const char *name)
{
	size_t len = strlen(name);
	return name[0] != '.' && len > 4 && len < sizeof(ab_overlay) && strcasecmp(name + len - 4, ".png") == 0;
}

static int by_name(const void *a, const void *b)
{
	return strcasecmp(*(char *const *)a, *(char *const *)b);
}

/* the name without its .png, at most LABEL_CHARS characters (UTF-8: never cut inside one) */
static void make_label(char *out, size_t size, const char *file)
{
	size_t len = strlen(file) - 4, i, cut = len;
	int n = 0;

	for (i = 0; i < len; i++) {
		if (((unsigned char)file[i] & 0xc0) == 0x80)
			continue;
		if (n == LABEL_CHARS - 2)
			cut = i;	/* where the name ends if it turns out too long */
		if (n++ == LABEL_CHARS) {
			snprintf(out, size, "%.*s...", (int)cut, file);
			return;
		}
	}
	snprintf(out, size, "%.*s", (int)len, file);
}

int ab_overlay_scan(void)
{
	char path[MAXPATHLEN];
	struct dirent *e;
	DIR *d;
	int i;

	while (files_n > 0)
		free(files[--files_n]);
	d = folder_open(path, sizeof(path));
	if (d == NULL)
		return 0;
	while (files_n < AB_OVERLAY_MAX && (e = readdir(d)) != NULL) {
		if (!is_png(e->d_name))
			continue;
		files[files_n] = strdup(e->d_name);
		if (files[files_n] == NULL)
			break;
		files_n++;
	}
	closedir(d);
	qsort(files, files_n, sizeof(files[0]), by_name);
	for (i = 0; i < files_n; i++)
		make_label(labels[i], sizeof(labels[i]), files[i]);
	return files_n;
}

const char *ab_overlay_file(int i)
{
	return files[i];
}

const char *ab_overlay_label(int i)
{
	return labels[i];
}

unsigned int *ab_overlay_load(int w, int h)
{
	return ab_overlay_load_file(ab_overlay, w, h, ab_overlay_level_get());
}

unsigned int *ab_overlay_load_file(const char *file, int w, int h, int level)
{
	char dir[MAXPATHLEN], path[MAXPATHLEN + sizeof(ab_overlay) + 1];
	DIR *d;

	if (!is_png(file) || strpbrk(file, "/\\") != NULL) {
		SysPrintf("autobleem: overlay \"%s\" is not the name of a .png file\n", file);
		return NULL;
	}
	d = folder_open(dir, sizeof(dir));
	if (d == NULL) {
		SysPrintf("autobleem: overlay \"%s\" cannot be read: no Overlays folder\n", file);
		return NULL;
	}
	closedir(d);
	snprintf(path, sizeof(path), "%s/%s", dir, file);
	return ab_ui_image_argb(path, w, h, level);
}

void ab_overlay_config(const char *path)
{
	char line[sizeof(ab_overlay) + 32], *val, *end;
	FILE *f = fopen(path, "rb");

	if (f == NULL)
		return;
	while (fgets(line, sizeof(line), f) != NULL) {
		line[strcspn(line, "\r\n")] = 0;
		val = strstr(line, " = ");
		if (val == NULL)
			continue;
		*val = 0;
		val += 3;
		if (strcmp(line, "ab_overlay") == 0) {
			if (is_png(val))
				snprintf(ab_overlay, sizeof(ab_overlay), "%s", val);
			continue;
		}
		if (strcmp(line, "ab_ovl_on") == 0) {
			long n = strtol(val, &end, 16);
			if (end != val)
				ab_overlay_enabled = n != 0;
		} else if (strcmp(line, "ab_ovl_level") == 0) {
			long n = strtol(val, &end, 16);
			if (end != val)
				ab_overlay_level = (int)n;
		}
	}
	fclose(f);
	SysPrintf("autobleem: %s: overlay \"%s\", %s\n", path, ab_overlay, ab_overlay_enabled ? "on" : "off");
}
