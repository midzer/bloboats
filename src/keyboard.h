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

#ifndef _KEYBOARD_H_
#define _KEYBOARD_H_

#include <string>
#include <vector>

#include "SDL.h"

// A key repeats after being held this long, then in this interval (ms).
#define REPEATDELAY 550
#define REPEATINTERVAL 90

class keyboard
{
	public:
		// Events come in at any time; what they mean for the game only changes
		// with Tick(), which comes before every step of the game or of a menu.
		void Event(SDL_Keycode key, bool down);
		void Text(const char *utf8);
		void Tick(int ms);

		void Forget(); // no key counts as newly pressed, until pressed again
		void ReleaseAll();

		bool Hold(SDL_Keycode key) const; // even if it was only for a moment
		int Pressed(SDL_Keycode key) const; // 1: just pressed, 2: repeating
		SDL_Keycode AnyPressed() const; // 0: none

		const std::string &Typed() const { return typed; } // in this step, in capitals

		std::string getkeyname(SDL_Keycode key) const;

	private:
		struct state {
			SDL_Keycode key;
			bool down; // now
			bool hit; // pressed since the last Tick
			int now; // for Pressed
			int left; // ms until it repeats
		};

		const state *find(SDL_Keycode key) const;

		std::vector<state> keys; // all that are not entirely idle
		std::string typed, nexttyped;
};

#endif
