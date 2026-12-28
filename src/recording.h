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

#ifndef _RECORDING_H_
#define _RECORDING_H_

#include <stdio.h>
#include <stddef.h>
#include <string>
#include <vector>

#include "SDL_stdinc.h"

// The keys held in every step of a race. In a file, each run of equal steps
// takes two bytes: six bits for the keys, ten for the duration (less one).

#define RECORDVERSION 4

class recording {
public:
	void add(Uint8 controls);
	bool get(Uint8 *controls); // false at the end
	void rewind();
	bool empty() const { return runs.empty(); }

	bool save(const char *path) const;
	bool load(const char *path);

	Uint32 level = 0;
	std::string name; // of the player

private:
	std::vector<Uint16> runs;
	size_t pos = 0;
	int used = 0;
};

#endif
