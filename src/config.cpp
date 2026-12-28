/*
    Bloboats - a boat racing game by Blobtrox
    Copyright (C) 2006  Markus "MakeGho" Kettunen

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License along
    with this program; if not, write to the Free Software Foundation, Inc.,
    51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
*/

#include "config.h"

#include <stdio.h>
#include <string.h>

#include "path.h"
extern path *Path;

config::config() {
	keys[KEY_THRUST]=SDLK_UP;
	keys[KEY_REVERSE]=SDLK_DOWN;
	keys[KEY_CCW]=SDLK_LEFT;
	keys[KEY_CW]=SDLK_RIGHT;
	keys[KEY_JUMP]=SDLK_c;
	keys[KEY_TURN]=SDLK_SPACE;
	keys[KEY_ZOOMIN]=SDLK_f;
	keys[KEY_ZOOMOUT]=SDLK_r;
	keys[KEY_PAUSE]=SDLK_p;
}

// Bloboats 1.0 saved the key numbers of SDL 1.2. Returns 0 for unknown ones.
static SDL_Keycode sdl1key(int key) {
	static const SDL_Keycode from256[] = {
		SDLK_KP_0, SDLK_KP_1, SDLK_KP_2, SDLK_KP_3, SDLK_KP_4, SDLK_KP_5, SDLK_KP_6,
		SDLK_KP_7, SDLK_KP_8, SDLK_KP_9, SDLK_KP_PERIOD, SDLK_KP_DIVIDE, SDLK_KP_MULTIPLY,
		SDLK_KP_MINUS, SDLK_KP_PLUS, SDLK_KP_ENTER, SDLK_KP_EQUALS,
		SDLK_UP, SDLK_DOWN, SDLK_RIGHT, SDLK_LEFT, SDLK_INSERT, SDLK_HOME, SDLK_END,
		SDLK_PAGEUP, SDLK_PAGEDOWN,
		SDLK_F1, SDLK_F2, SDLK_F3, SDLK_F4, SDLK_F5, SDLK_F6, SDLK_F7, SDLK_F8, SDLK_F9,
		SDLK_F10, SDLK_F11, SDLK_F12, SDLK_F13, SDLK_F14, SDLK_F15, 0, 0, 0,
		SDLK_NUMLOCKCLEAR, SDLK_CAPSLOCK, SDLK_SCROLLLOCK, SDLK_RSHIFT, SDLK_LSHIFT,
		SDLK_RCTRL, SDLK_LCTRL, SDLK_RALT, SDLK_LALT, SDLK_RGUI, SDLK_LGUI, SDLK_LGUI,
		SDLK_RGUI, SDLK_MODE
	};
	const int known = sizeof(from256)/sizeof(*from256);

	if (key == 19) return SDLK_PAUSE;
	if (key > 0 && key < 256) return key;
	if (key >= 256 && key < 256+known) return from256[key-256];
	return 0;
}

static int clamped(int n, int low, int high) {
	return n < low ? low : n > high ? high : n;
}

void config::load() {
	FILE *fp = fopen( Path->priv("config.dat").c_str(), "r");
	if (!fp) return;

	char line[200];
	int nextkey = 0;

	while (fgets(line, sizeof(line), fp)) {
		char name[32];
		float value;
		int n;

		if (sscanf(line, "%31s %f", name, &value) != 2) continue;

		if (strcmp(name, "zoomlevel") == 0) {
			if (value > 0.05 && value < 20.0) zoomlevel = value;
			continue;
		}

		if (sscanf(line, "%*s %d", &n) != 1) continue;

		if (strcmp(name, "resolution") == 0) {
			int w = (Uint32)n >> 16, h = n & 0xFFFF;
			reswidth = w > 0 && h > 0 ? w : 0;
			resheight = w > 0 && h > 0 ? h : 0;
		}
		else if (strcmp(name, "decoration") == 0) decoration = n >= 0 && n <= 2 ? n : DEC_FULL;
		else if (strcmp(name, "currentplayer") == 0) currentplayer = n >= 0 && n < 6 ? n : -1;
		else if (strcmp(name, "showghost") == 0) showghost = n == 1;
		else if (strcmp(name, "sounds") == 0) sounds = n == 1;
		else if (strcmp(name, "key") == 0 || strcmp(name, "sdl2key") == 0) {
			SDL_Keycode key = name[0] == 'k' ? sdl1key(n) : n;
			if (nextkey < KEYS && key) keys[nextkey] = key;
			nextkey++;
		}
		else if (strcmp(name, "newtimes") == 0) newtimes = n;
		else if (strcmp(name, "music") == 0) music = n;
		else if (strcmp(name, "musicvol") == 0) musicvol = clamped(n, 0, 10);
		else if (strcmp(name, "soundvol") == 0) soundvol = clamped(n, 0, 10);
		else if (strcmp(name, "fullscreen") == 0) fullscreen = n != 0;
		else if (strcmp(name, "fps") == 0) fps = n;
	}

	fclose(fp);
}


void config::save() {
	FILE *fp = fopen( Path->priv("config.dat").c_str(), "w");
	if (!fp) {
		fprintf (stderr, "Couldn't save the settings.\n");
		return;
	}

	fprintf (fp, "resolution %d\n", (int)((Uint32)reswidth << 16 | resheight));
	fprintf (fp, "decoration %d\n", decoration);
	fprintf (fp, "currentplayer %d\n", currentplayer);
	fprintf (fp, "showghost %d\n", showghost);
	fprintf (fp, "sounds %d\n", sounds);

	for (int i=0; i<KEYS; i++) {
		fprintf (fp, "sdl2key %d\n", (int)keys[i]);
	}

	fprintf (fp, "zoomlevel %f\n", zoomlevel);
	fprintf (fp, "newtimes %d\n", (int)newtimes);
	fprintf (fp, "music %d\n", music);

	fprintf (fp, "musicvol %d\n", musicvol);
	fprintf (fp, "soundvol %d\n", soundvol);

	fprintf (fp, "fullscreen %d\n", fullscreen);
	fprintf (fp, "fps %d\n", fps);

	fclose(fp);
	Path->saved("config.dat");
}
