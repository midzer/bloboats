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

#ifndef _CONFIG_H_
#define _CONFIG_H_

#include "SDL.h"

enum KEY { KEY_THRUST, KEY_REVERSE, KEY_CCW, KEY_CW, KEY_JUMP, KEY_TURN, KEY_ZOOMIN, KEY_ZOOMOUT, KEY_PAUSE, KEYS };

const Uint32 ALL_TUX = (1<<3)|(1<<7)|(1<<11)|(1<<13)|(1<<16)|(1<<17);

const int DEC_FULL = 2;
const int DEC_LOW = 1;
const int DEC_UGLY = 0;

class config {
public:
	config();
	void load();
	void save();

	int reswidth = 0; // 0: that of the desktop
	int resheight = 0;

	int decoration = DEC_FULL;
	bool showghost = true;

	int currentplayer = -1;
	bool sounds = true;
	int music = 0;

	SDL_Keycode keys[KEYS];

	float zoomlevel = 1.0;
	Uint32 newtimes = 0;

	int soundvol = 10;
	int musicvol = 6;

	bool fullscreen = true;

	int fps = 0;

	bool nolimit = false;

};

#endif
