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

#include "keyboard.h"

const keyboard::state *keyboard::find(SDL_Keycode key) const {
	for (const state &s : keys) if (s.key == key) return &s;
	return 0;
}

void keyboard::Event(SDL_Keycode key, bool down) {
	state *s = const_cast<state*>(find(key));
	if (!s) {
		if (!down) return;
		keys.push_back(state());
		s = &keys.back();
		s->key = key;
	}
	if (down && !s->down) s->hit = true;
	s->down = down;
}

void keyboard::Text(const char *utf8) {
	for (; *utf8; utf8++) {
		char ch = *utf8;
		if (ch >= 'a' && ch <= 'z') ch += 'A'-'a';
		nexttyped += ch;
	}
}

void keyboard::Tick(int ms) {
	typed.swap(nexttyped);
	nexttyped.clear();

	size_t kept = 0;
	for (state s : keys) {
		if (s.hit) {
			s.hit = false;
			s.now = 1;
			s.left = REPEATDELAY;
		} else if (s.down) {
			s.now = 0;
			s.left -= ms;
			if (s.left <= 0) {
				s.left += REPEATINTERVAL;
				s.now = 2;
			}
		} else continue; // let go
		keys[kept++] = s;
	}
	keys.resize(kept);
}

void keyboard::Forget() {
	for (state &s : keys) {
		s.hit = false;
		s.now = 0;
		s.left = REPEATDELAY;
	}
	typed.clear();
	nexttyped.clear();
}

void keyboard::ReleaseAll() {
	keys.clear();
	typed.clear();
	nexttyped.clear();
}

bool keyboard::Hold(SDL_Keycode key) const {
	const state *s = find(key);
	return s && (s->down || s->now == 1);
}

int keyboard::Pressed(SDL_Keycode key) const {
	const state *s = find(key);
	return s ? s->now : 0;
}

SDL_Keycode keyboard::AnyPressed() const {
	for (const state &s : keys) {
		if (s.now == 1 && s.key != SDLK_NUMLOCKCLEAR && s.key != SDLK_CAPSLOCK && s.key != SDLK_SCROLLLOCK) return s.key;
	}
	return 0;
}

std::string keyboard::getkeyname(SDL_Keycode key) const {
	const char *name = SDL_GetKeyName(key);
	return *name ? name : "unknown key";
}
