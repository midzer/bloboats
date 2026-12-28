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

#ifndef _GAME_H_
#define _GAME_H_

#include <vector>

#include "SDL_stdinc.h"

#include "vec.h"
#include "level.h"
#include "model.h"
#include "recording.h"
#include "text.h"

const Uint32 ms_physframetime = 5; // 1 frame / 5 ms => 200 frames / s
const double dt = 0.001*ms_physframetime; // 0.005 seconds per frame = delta time = dt
// dt is now fixed to be 0.005 -- can't change anymore easily! optimizing

#define RECORD_RIGHT 1
#define RECORD_UP 2
#define RECORD_LEFT 4
#define RECORD_DOWN 8
#define RECORD_SPACE 16
#define RECORD_C 32

// A race: the level, the boats and everything else that moves. It needs neither
// a window nor the time of day. Equal controls always give an equal race.

class game {
public:
	enum result { RUNNING, FINISHED, FAILED };

	game();
	~game();

	// With a player, a ghost of the recording (or none) comes along. Without one,
	// the recording is shown. The game only refers to it. Exits if there is no
	// such level.
	void load(Uint32 level, bool player, recording *ghost);

	// One frame of dt seconds. The controls are the RECORD_ values of the keys
	// held, but RECORD_SPACE only when just pressed.
	result step(Uint8 controls);

	void display(float ghostalpha);

	// tutorial texts to be shown now
	void displaytexts();

	model *followed(); // the boat to be shown
	int music; // of this level, or -1

	double t; // time elapsed in seconds; after FINISHED, that of the winner

	model *malli; // the player's boat
	model *ghostboat;
	model *goal;
	model *mallidead; // debris
	model *ghostdead;
	level *taso;
	std::vector <model*> enemies;

	recording record; // of this race

	bool tuxfound;

	float fwd; // how far the view is ahead of the boat, for a zoom level of 1

	void showtextures(); // F1, then H, 4 and X: marks edges even if they are plain

private:
	game(const game&);
	game &operator=(const game&);

	void setedge(int wall, int side, int type, float f);

	void act(model *m);
	Uint8 control(model *boat, Uint8 controls); // returns those that had an effect
	void turnview();
	void boatsounds(model *boat, float mindamage);
	void engine(bool on);
	model *touched(model *boat, bool tuxes);
	void crash(model *enemy);

	std::vector <text> texts;

	float goalr;
	recording *ghost;
	bool ghostready; // recording has ended
	bool ghostgone; // it has reached the goal before the player

	float targetfwd;

	int deadsteps; // since the followed boat was wrecked

	double clonktime, splashtime;

	GLuint iceID;
	GLuint groundID;
};

#endif
