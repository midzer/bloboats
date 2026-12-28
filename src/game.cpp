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

#include "game.h"

#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "graphics.h"
#include "window.h"
#include "font.h"
#include "config.h"
#include "media.h"
#include "water.h"
#include "path.h"

#include "models/paatti.h"
#include "models/hirvio.h"
#include "models/invader.h"
#include "models/broken.h"
#include "models/boulder.h"
#include "models/tux.h"

extern path *Path;
extern graphics Graphics;
extern window Window;
extern font Font_bl;
extern config Config;
extern media Media;
extern water Water;

static const int DEADWAIT = 600; // steps to wait after death: 3 s

static const int VROOM = 0; // channel

game::game() : music(-1), t(0), malli(0), ghostboat(0), goal(0), mallidead(0), ghostdead(0),
	taso(0), tuxfound(false), fwd(11.35), goalr(0), ghost(0), ghostready(false), ghostgone(false),
	targetfwd(fwd), deadsteps(0), clonktime(-1000), splashtime(-1000), iceID(0), groundID(0)
{
}

game::~game() {
	delete malli;
	delete ghostboat;
	delete goal;

	delete taso;

	delete mallidead;
	delete ghostdead;

	for (size_t i=0; i<enemies.size(); i++) delete enemies[i];

	sound::HaltChannel(VROOM);
	sound::ChannelVolume(VROOM, (int)(12.8*Config.soundvol) );
}

static model *makeboat(const float *s, const char *tex) { // x, y, vx, vy, angle
	model *boat = new paatti(s[0], s[1], s[4], 0.4, tex);
	for (int i=0; i<boat->numparticles; i++) boat->p[i].v = vec(s[2], s[3]);
	return boat;
}

void game::setedge(int i, int side, int type, float f) {
	if (i<0 || i>=taso->numwalls) return;
	wall &w = taso->w[i];

	if (type == WALL_GROUND) w.setgroundtexture(groundID);
	else if (type == WALL_ICE) w.seticetexture(iceID);
	else return;

	if (side==0) {
		w.type_ab=type;
		w.f_ab=f;
	}
	if (side==1) {
		w.type_ac=type;
		w.f_ac=f;
	}
	if (side==2) {
		w.type_bc=type;
		w.f_bc=f;
	}
}

void game::showtextures() {
	for (int i=0; i<taso->numwalls; i++) {
		taso->w[i].seticetexture(iceID);
		taso->w[i].setgroundtexture(groundID);
	}
}

void game::load(Uint32 number, bool player, recording *replay) {
	std::string name = "levels/meri"+std::to_string(number);
	std::string file = Path->data(name+".dat");

	FILE *dat = fopen(file.c_str(), "r");
	if (!dat) {
		fprintf (stderr, "Can't open '%s'! Critical\n", file.c_str());
		exit(1);
	}

	char mdl[200], levtex[200], shiptex[200], goaltex[200], groundtex[200];
	char icetex[200], tentacletex[200], invadertex[200], bouldertex[200], tuxtex[200];

	float lx,ly,lrot,lscale, ship[5], gx,gy;

	if ( fscanf(dat, "%190s\n%190s\n%190s\n%190s\n%190s\n%190s\n%190s\n%190s\n%190s\n%190s\n%d\n%f %f %f %f\n%f %f %f %f %f\n%f %f %f",
		mdl, levtex, shiptex, goaltex, groundtex, icetex, tentacletex, invadertex, bouldertex, tuxtex,
		&music,
		&lx, &ly, &lrot, &lscale, &ship[0],&ship[1],&ship[2],&ship[3],&ship[4], &gx,&gy,&goalr) != 23 )
	{
		fprintf (stderr, "File '%s' is corrupted! Critical!\n", file.c_str());
		exit(1);
	}

	iceID = Graphics.texture( Path->data(icetex) );
	groundID = Graphics.texture( Path->data(groundtex) );

	taso = new level(mdl, lx, ly, lrot, lscale, levtex);

	if (replay) {
		ghost = replay;
		ghost->rewind();
		ghostboat = makeboat(ship, shiptex);
	}
	if (player) malli = makeboat(ship, shiptex);

	goal = new paatti(gx, gy, 3.14159, 0.4, goaltex);

	// Edge data

	while (1) {
		int i, j, type;
		float f;

		if (fscanf(dat, "%d.%d=%d,%f\n", &i, &j, &type, &f) != 4) break;
		setedge(i, j, type, f);
	}

	// load enemies

	while (1) {
		int type;
		float x, y, a, s;
		if (fscanf(dat, "enemy %d %f %f %f %f\n", &type, &x, &y, &a, &s) != 5) break;

		switch(type) {
			case ENEMY_TENTACLE:
				enemies.push_back(new hirvio(x, y, a, 0.2*s, tentacletex));
			break;
			case ENEMY_INVADER:
				enemies.push_back(new invader(x, y, a, s, invadertex));
			break;
			case ENEMY_BOULDER:
				enemies.push_back(new boulder(x, y, a, s, bouldertex));
			break;
			case ENEMY_TUX:
				enemies.push_back(new tux(x, y, a, s, tuxtex));
			break;
			default:
			break;
		}
	}
	fclose(dat);

	// Tutorial texts, etc.

	FILE *tfile = fopen( Path->data(name+".tdt").c_str(), "r" );
	if (tfile) {
		char s[1024], d[1024];
		int lnum;
		float ax, ay, bx, by;

		while (fgets(s, sizeof(s), tfile) ) {
			if ( sscanf(s, "%d %f %f %f %f %1023s", &lnum, &ax, &ay, &bx, &by, d) != 6) break;
			texts.push_back( text(lnum, d, vec(ax, ay), vec(bx, by) ) );
		}
		fclose(tfile);
	}

	record.level = number;

	Water.set_t(t);
	sound::PlayChunk(VROOM, Media.vroom, -1);
	engine(false);
}

model *game::followed() {
	return malli ? malli : ghostboat;
}

void game::engine(bool on) {
	sound::ChannelVolume(VROOM, (int)((on ? 0.80 : 0.40)*12.8*Config.soundvol) );
}

// The view swings to the other side of the boat when it turns.
void game::turnview() {
	targetfwd *= -1;
	fwd /= 1.01;
}

Uint8 game::control(model *boat, Uint8 controls) {
	bool shown = boat == followed();

	if (controls & RECORD_LEFT) boat->bendleft(dt);
	if (controls & RECORD_RIGHT) boat->bendright(dt);
	if (controls & RECORD_C) boat->strive(dt);

	if (controls & RECORD_SPACE) {
		if (!boat->flip(taso->w, taso->numwalls)) controls &= ~RECORD_SPACE; // blocked
		else if (shown) turnview();
	}

	if (controls & RECORD_UP) boat->stretchup(dt);
	if (controls & RECORD_DOWN) boat->stretchdown(dt);

	if (shown) engine(controls & (RECORD_UP|RECORD_DOWN));
	return controls;
}

void game::act(model *m) {
	m->settime(t);
	m->springs_act(dt);
	m->update(dt);
	m->particles_act(dt, taso->w, taso->numwalls, t);
}

void game::boatsounds(model *boat, float mindamage) {
	// these reset what they return
	float damage = boat->getdamage();
	float splash = boat->getwaterdamage();

	if (damage > mindamage && t-clonktime > 1.0) {
		sound::PlayChunk(-1, Media.clonk, 0);
		clonktime = t;
	}

	float a = fmin(1.0, (t-splashtime)/2.0);
	if (splash > 5.0 && a > 0.2) {
		sound::ChunkVolume(Media.splash, (int)((splash*4+30)*a));
		sound::PlayChunk(-1, Media.splash, 0);
		splashtime = t;
	}
}

// Finds the enemy that a boat touches. Tuxes are collected on the way.
model *game::touched(model *boat, bool tuxes) {
	vec mid = boat->midpoint();
	const float r2 = 8.5*8.5; // tentacle is the tallest..

	for (size_t e=0; e<enemies.size(); e++) {
		model *enemy = enemies[e];
		if (enemy->type == ENEMY_TUX && !tuxes) continue;
		if ( (mid - enemy->midpoint()).abs2() > r2 ) continue;

		for (int i=0; i<PAATTI_TOUCHPOINTS; i++) {
			if (!enemy->checkwalls(boat->p[paatti_tp[i]].p)) continue;
			if (enemy->type != ENEMY_TUX) return enemy;
			if (boat == malli) tuxfound = true;
		}
	}
	return 0;
}

void game::crash(model *enemy) {
	if (enemy->type == ENEMY_TENTACLE || enemy->type == ENEMY_INVADER) {
		sound::PlayChunk(-1, Media.roarr, 0);
	}
	sound::HaltChannel(VROOM); // engines halt
	sound::ChannelVolume(VROOM, (int)(12.8*Config.soundvol) );
	sound::PlayChunk(-1, Media.explosion, 0);
}

game::result game::step(Uint8 controls) {

	// controls

	Uint8 ghostcontrols = 0;
	if (ghost && !ghostready && !ghostgone && !ghostdead) {
		if (!ghost->get(&ghostcontrols)) {
			ghostready = true;
			if (!malli) {
				t = 0.0; // the recorded boat has not reached the goal
				return FINISHED;
			}
		}
	}

	if (malli && !mallidead) {
		if ((controls & RECORD_UP) && (controls & RECORD_DOWN)) controls &= ~(RECORD_UP|RECORD_DOWN);
		record.add( control(malli, controls) );
	}

	bool ghostplays = ghost && !ghostgone && !ghostdead;
	if (ghostplays) control(ghostboat, ghostcontrols);

	// physics

	Water.set_t(t);

	float turn = 1.5*dt*sqrt(fmax(0.0, targetfwd*targetfwd-fwd*fwd))*3.14159;
	if (fwd < targetfwd) fwd = fmin(targetfwd, fwd+turn);
	else if (fwd > targetfwd) fwd = fmax(targetfwd, fwd-turn);

	if (malli && !mallidead) {
		act(malli);
		boatsounds(malli, 15.0);
	}
	if (ghostplays) {
		act(ghostboat);
		if (!malli) boatsounds(ghostboat, 0.0);
	}
	if (mallidead) act(mallidead);
	if (ghostdead) act(ghostdead);
	act(goal);

	// check goal
	if (malli && !mallidead && malli->checkgoal(goal->midpoint(), goalr)) {
		sound::HaltChannel(VROOM);
		sound::ChannelVolume(VROOM, (int)(12.8*Config.soundvol) );
		sound::PlayChunk(-1, Media.finish, 0);
		return FINISHED;
	}
	if (ghostplays && ghostboat->checkgoal(goal->midpoint(), goalr)) {
		if (!malli) return FINISHED;
		ghostgone = true;
		ghostplays = false;
	}

	for (size_t i=0; i<enemies.size(); i++) {
		act(enemies[i]);
		enemies[i]->updatewalls();
	}

	double x = followed()->midpoint().x;
	if (!(x >= -10000.0 && x <= 10000.0)) return FAILED;

	// player and ghost vs. enemies

	if (malli && !mallidead) {
		if (model *enemy = touched(malli, true)) {
			mallidead = new broken(malli);
			crash(enemy);
		}
	}
	if (ghostplays) {
		// the ghost doesn't collect the player's tuxes :)
		if (model *enemy = touched(ghostboat, !malli)) {
			ghostdead = new broken(ghostboat);
			if (!malli) crash(enemy);
		}
	}

	// enemy collisions

	for (size_t i=0; i<enemies.size(); i++) {
		vec d = enemies[i]->midpoint() - vec(Window.centerx, Window.centery); // distance

		float p = enemies[i]->getwaterdamage();
		if (p > 5.0) {
			float vol = fmin(127.0, 1270.0*p/d.abs2());
			if (vol > 50) {
				sound::ChunkVolume(Media.splash, (int)vol );
				sound::PlayChunk(-1, Media.splash, 0);
			}
		}

		p = enemies[i]->getdamage();
		if (p > 5.0) {
			float vol = fmin(127.0, 1270.0*p/d.abs());
			if (vol > 50) {
				sound::ChunkVolume(Media.bump, (int)vol );
				sound::PlayChunk(-1, Media.bump, 0);
			}
		}
	}

	t+=dt;

	if (malli ? mallidead : ghostdead) {
		if (++deadsteps >= DEADWAIT) return FAILED;
	}
	return RUNNING;
}

void game::display(float ghostalpha) {
	glDisable(GL_BLEND);
	goal->display();

	if (ghost && !ghostgone) {
		if (ghostalpha < 0.995) {
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			glColor4f(1.0, 1.0, 1.0, ghostalpha);
		}
		if (ghostdead) ghostdead->display();
		else ghostboat->display();
		glColor4f(1.0, 1.0, 1.0, 1.0);
		glDisable(GL_BLEND);
	}

	if (malli) {
		if (mallidead) mallidead->display();
		else malli->display();
	}

	// draw tentacles and others
	for (size_t i=0; i<enemies.size(); i++) enemies[i]->display();

	taso->display();
}

void game::displaytexts() {
	vec mp = followed()->midpoint();

	for (size_t i=0; i<texts.size(); i++) {
		const text &txt = texts[i];
		if (mp.x >= txt.lu.x && mp.x <= txt.rl.x && mp.y <= txt.lu.y && mp.y >= txt.rl.y) {
			Font_bl.WriteString( txt.str, 0, 14*txt.line, 14);
		}
	}
}
