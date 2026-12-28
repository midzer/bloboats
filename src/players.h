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

#ifndef _PLAYERS_H_
#define _PLAYERS_H_

#include <string>
#include <vector>

#include "SDL_stdinc.h"

#define NICK_MAXLEN 10
#define MAXLEVELS 30
#define MAXPLAYERS 6
#define TIMES 10

const float NOTIME = 9*60.0+59.0; // or more: nobody has made it

struct player {
	std::string name;
	bool inuse = false;
	double times[MAXLEVELS][TIMES] = {}; // 0: none
	Uint32 tuxfound = 0; // one bit per level
};

struct levelinfo {
	std::string name;
	float times[TIMES]; // the best of all players
	std::string nicks[TIMES];
	float rank[2]; // up to these a time is good or fair
};

enum { MSG_NOTHING, MSG_TIME, MSG_RECORD, MSG_TOPTEN, MSG_FAILED };

class players {
public:
	void load(); // exits if there are no levels

	player *current(); // 0 if none is selected
	bool played(int level) const; // finished by the current player, or cheating
	// 0: played, 1: may be played, 2: locked, as there are three others to play first
	int lock(int level) const;

	void setname(int num, const std::string &name); // a new player
	void erase(int num);

	int addtime(int level, double time); // returns an MSG_ value

	void save();

	player Player[MAXPLAYERS];
	std::vector<levelinfo> levels;

	bool cheatmode = false;

private:
	void loadlevels();
	void savelevels();
};

std::string timestring(double time); // 1:23.45

#endif
