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

#include "media.h"

#include <string>

#include "path.h"

extern path *Path;

void media::FreeStuff() {
	for (sound::chunk **c : {&menuselect, &menuenter, &splash, &clonk, &finish, &vroom, &roarr, &explosion, &bump}) {
		sound::FreeChunk(*c);
		*c = 0;
	}
}

void media::LoadStuff() {
	vroom = sound::LoadWAV( Path->data("sounds/vroom.wav") );
	finish = sound::LoadWAV( Path->data("sounds/finish.wav") );
	splash = sound::LoadWAV( Path->data("sounds/splash.wav") );
	menuselect = sound::LoadWAV( Path->data("sounds/menuselect.wav") );
	menuenter = sound::LoadWAV( Path->data("sounds/menuenter.wav") );
	clonk = sound::LoadWAV( Path->data("sounds/clonk.wav") );
	roarr = sound::LoadWAV( Path->data("sounds/roarr.wav") );
	explosion = sound::LoadWAV( Path->data("sounds/explosion.wav") );
	bump = sound::LoadWAV( Path->data("sounds/bump.wav") );
}

void media::PlayMusic(int i) {
	std::string file = "music"+std::to_string(i)+".ogg";
#ifdef __EMSCRIPTEN__
	sound::PlayMusic(file); // next to the page, not in its data
#else
	sound::PlayMusic( Path->data("sounds/"+file) );
#endif
}
