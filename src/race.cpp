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

#include "race.h"

#include <math.h>
#include <stdio.h>
#include <string>

#include "config.h"
#include "font.h"
#include "graphics.h"
#include "keyboard.h"
#include "media.h"
#include "menu.h"
#include "path.h"
#include "players.h"
#include "window.h"

extern config Config;
extern font Font, Font_bl;
extern graphics Graphics;
extern keyboard Keyboard;
extern media Media;
extern path *Path;
extern players Players;
extern window Window;

static std::string ghostfile(int level) {
	return "ghost/meri"+std::to_string(level)+".brc";
}

// The screen of a race or of a replay of one. F1 shows information for level
// makers; H, 4 and X then allow to edit the edges.

class race : public screen {
public:
	race(int level, recording *replay, std::function<void(game &Game, bool completed)> over);

	int interval() { return ms_physframetime; }
	void tick();
	void draw();
	void hidden() { if (!Config.nolimit) paused = true; }
	const char *touchkeys();

private:
	void zoom(double q);
	void drawbackground();
	void drawinfo();
	void edit(int wall, int side);
	void savemapinfo();
	void end(bool completed);

	game Game;
	recording ghost;
	std::function<void(game&, bool)> over;
	bool replaying;

	bool paused;
	bool infomode = false;
	bool cheatmode = false;
	int editing = 0; // F9, F10 or F12 has been pressed

	Uint32 fpssince;
	int frames = 0;
	int fps = 0;
};

race::race(int level, recording *replay, std::function<void(game&, bool)> over) :
	over(over), replaying(replay != 0), paused(!replay), fpssince(SDL_GetTicks())
{
	recording *shown = replay;
	if (!replay && Config.showghost && ghost.load(Path->priv(ghostfile(level)).c_str())) shown = &ghost;

	Game.load(level, !replay, shown);
	selectmusic(Game.music);
}

void race::end(bool completed) {
	if (closed) return;
	closed = true;
	SDL_ShowCursor(SDL_DISABLE);
	over(Game, completed);
}

void race::zoom(double q) {
	float showx = 50*Config.zoomlevel*Window.width/Window.height;
	if ( (q > 1 && showx < 100.0) || (q < 1 && showx > 10.0) ) Config.zoomlevel *= q;
}

const char *race::touchkeys() {
	return replaying ? "replay" : paused ? "paused" : "race";
}

void race::tick() {
	if (Keyboard.Pressed(SDLK_ESCAPE)) {
		end(false);
		return;
	}

	if (!SDL_GetKeyboardFocus() && !Config.nolimit) paused = true;

	const SDL_Keycode *keys = Config.keys;

	if (Keyboard.Pressed(SDLK_F2)==1) Config.fps = !Config.fps;
	if (Keyboard.Hold(keys[KEY_ZOOMOUT])) zoom(exp(1.001*dt));
	if (Keyboard.Hold(keys[KEY_ZOOMIN])) zoom(exp(-1.001*dt));

	if (!replaying) {
		if (Keyboard.Pressed(SDLK_F1)==1) {
			infomode = !infomode;
			SDL_ShowCursor(infomode ? SDL_ENABLE : SDL_DISABLE);
		}
		if (infomode && !cheatmode && Keyboard.Hold(SDLK_h) && Keyboard.Hold(SDLK_4) && Keyboard.Hold(SDLK_x)) {
			cheatmode = true;
			Game.showtextures();
		}
		for (int key : {SDLK_F9, SDLK_F10, SDLK_F12}) {
			if (cheatmode && infomode && Keyboard.Pressed(key)) editing = key;
		}
	}

	if (Keyboard.Pressed(keys[KEY_PAUSE])==1) {
		paused = true;
		return;
	}

	if (paused) {
		bool go = false;
		for (int k=KEY_THRUST; k<=KEY_TURN; k++) if (Keyboard.Hold(keys[k])) go = true;
		if (!go || !SDL_GetKeyboardFocus()) return;
		paused = false; // and start with the next step
		return;
	}

	Uint8 controls = 0;
	if (Keyboard.Hold(keys[KEY_CCW])) controls |= RECORD_LEFT;
	if (Keyboard.Hold(keys[KEY_CW])) controls |= RECORD_RIGHT;
	if (Keyboard.Hold(keys[KEY_JUMP])) controls |= RECORD_C;
	if (Keyboard.Pressed(keys[KEY_TURN])==1) controls |= RECORD_SPACE;
	if (Keyboard.Hold(keys[KEY_THRUST])) controls |= RECORD_UP;
	if (Keyboard.Hold(keys[KEY_REVERSE])) controls |= RECORD_DOWN;

	game::result result = Game.step(controls);
	if (result != game::RUNNING) end(result == game::FINISHED);
}

void race::drawbackground() {
	if (Config.decoration != DEC_FULL) return;

	glDisable(GL_BLEND);
	glDisable(GL_TEXTURE_2D);

	float y_max = fmin(100.0, fmax(0.0, Graphics.backprojecty(0)));
	float y_min = fmin(100.0, fmax(0.0, Graphics.backprojecty(Window.height)));

	float g1 = 0.85 - 0.005*y_max;
	float g2 = 0.85 - 0.005*y_min;

	glBegin(GL_QUADS);

	glColor3f(g1, g1, 1.0);
	glVertex2f(0,0);

	glColor3f(g1, g1+0.01, 1.0);
	glVertex2f(Window.width,0);

	glColor3f(g2, g2*0.7, 1.0);
	glVertex2f(Window.width,Window.height);

	glColor3f(g2, g2*0.7+0.01, 1.0);
	glVertex2f(0,Window.height);

	glEnd();
	glColor3f(1.0,1.0,1.0);

	glEnable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);
}

void race::edit(int number, int side) {
	if (number < 0) return;
	wall &w = Game.taso->w[number];
	int &type = side==0 ? w.type_ab : side==1 ? w.type_ac : w.type_bc;
	double &f = side==0 ? w.f_ab : side==1 ? w.f_ac : w.f_bc;

	if (editing == SDLK_F9) {
		type = (type+1)%WALL_TYPES;
		f = -1.0;
	} else f *= -1;
}

void race::savemapinfo() {
	FILE *fp = fopen("mapinfo.txt", "w");
	if (!fp) {
		fprintf (stderr, "Couldn't open mapinfo.txt for writing.\n");
		return;
	}
	fprintf (fp, "Map information:\n");
	for (int i=0; i<Game.taso->numwalls; i++) {
		const wall &w = Game.taso->w[i];
		if (w.type_ab > 0) fprintf (fp, "%d.0=%d,%f\n", i, w.type_ab, w.f_ab);
		if (w.type_ac > 0) fprintf (fp, "%d.1=%d,%f\n", i, w.type_ac, w.f_ac);
		if (w.type_bc > 0) fprintf (fp, "%d.2=%d,%f\n", i, w.type_bc, w.f_bc);
	}
	fclose(fp);
}

// The closest things to the mouse cursor
void race::drawinfo() {
	int mx, my;
	SDL_GetMouseState(&mx, &my);
	vec m = Window.frommouse(mx, my);

	double best = 1000;
	int closestw = -1, closestside = -1, closesttype = -1;
	for (int i=0; i<Game.taso->numwalls; i++) {
		const wall &w = Game.taso->w[i];
		const vec middle[3] = {w.centerab, w.centerac, w.centerbc};
		const int types[3] = {w.type_ab, w.type_ac, w.type_bc};
		for (int side=0; side<3; side++) {
			double d = (middle[side]-m).abs();
			if (d < best) {
				best = d;
				closestw = i;
				closestside = side;
				closesttype = types[side];
			}
		}
	}

	if (editing == SDLK_F12) savemapinfo();
	else if (editing) edit(closestw, closestside);
	editing = 0;

	const model *boat = Game.malli;

	best = 1000;
	int closestp = -1;
	for (int i=0; i<boat->numparticles; i++) {
		double d = (boat->p[i].p - m).abs();
		if (d < best) {
			best = d;
			closestp = i;
		}
	}

	best = 1000;
	int closests = -1;
	for (int i=0; i<boat->numsprings; i++) {
		double d = ((boat->s[i].p1->p + boat->s[i].p2->p)/2 - m).abs();
		if (d < best) {
			best = d;
			closests = i;
		}
	}

	char text[200];
	snprintf (text, sizeof(text), "NEAREST PARTICLE: %d", closestp);
	Font_bl.WriteString(text, 1, 1, 16);
	snprintf (text, sizeof(text), "NEAREST SPRING: %d", closests);
	Font_bl.WriteString(text, 1, 16, 16);
	snprintf (text, sizeof(text), "X: %f  Y: %f", m.x, m.y);
	Font_bl.WriteString(text, 1, 31, 16);
	snprintf (text, sizeof(text), "NEAREST WALL: %d.%d", closestw, closestside);
	Font_bl.WriteString(text, 1, 47, 16);
	snprintf (text, sizeof(text), "WALL TYPE: %d", closesttype);
	Font_bl.WriteString(text, 1, 63, 16);
}

void race::draw() {
	// set camera to follow player
	vec c = Game.followed()->midpoint();
	Window.Viewarea(50*Config.zoomlevel*Window.width/Window.height, 50*Config.zoomlevel);
	Window.Center(c.x + Game.fwd*Config.zoomlevel, c.y);

	if (Config.decoration == DEC_FULL) Graphics.clear(0.0, 0.0, 0.0);
	else Graphics.clear(0.65, 0.58, 1.0);

	drawbackground();
	Game.display(replaying ? 1.0 : 0.3);
	if (infomode) drawinfo();

	char text[64];
	int tm = (int)(100.0*Game.t);
	snprintf (text, sizeof(text), "%d:%.2d.%.2d", (tm/6000)%60, (tm/100)%60, tm%100);
	Font.WriteString(text, Window.width-1-20*8, 1, 21);

	frames++;
	Uint32 now = SDL_GetTicks();
	if (now-fpssince >= 1000) {
		fps = (int)(frames*1000.0/(now-fpssince)+0.5);
		fpssince = now;
		frames = 0;
	}
	if (Config.fps) {
		snprintf (text, sizeof(text), "%d FPS", fps);
		Font.WriteString(text, Window.width-1-20*8, 21, 21);
	}

	if (paused) {
		const std::string one = "PAUSED", two = "START PLAYING TO UNPAUSE";
		Font.WriteString (one, Window.width/2-30.0*(one.size()-1), Window.height/2-100.0, 60.0);
		Font.WriteString (two, Window.width/2-12.0*(two.size()-1), Window.height/2-30.0, 24.0);
	}

	// tutorial texts and so on
	Game.displaytexts();
}


screen *newrace(int level, std::function<void(int, double)> finished) {
	return new race(level, 0, [level, finished](game &Game, bool completed) {
		player *p = Players.current();
		if (!p) return;

		if (Game.tuxfound) p->tuxfound |= (1<<level);

		Game.record.name = p->name;
		if (Game.record.save(Path->priv("records/last.brc").c_str())) Path->saved("records/last.brc");
		else fprintf (stderr, "Couldn't save the replay.\n");

		int message = MSG_FAILED;
		if (completed && Game.t >= 0.01) {
			message = Players.addtime(level, Game.t);

			// a broken ghost, or one of an older version, is replaced as well
			recording old;
			std::string file = ghostfile(level);
			bool broken = Path->exists(Path->priv(file)) && !old.load(Path->priv(file).c_str());
			if ( (message == MSG_RECORD || broken) && Game.record.save(Path->priv(file).c_str())) Path->saved(file);
		}
		savesettings();
		finished(message, Game.t);
	});
}


// Title and time of a recording

class replayscreen : public screen {
public:
	replayscreen(const std::string &file) {
		if (!replay.load(file.c_str()) || replay.level >= Players.levels.size()) {
			fprintf (stderr, "Broken record file \"%s\".\n", file.c_str());
			closed = true;
		}
	}

	void tick() {
		if (Keyboard.Pressed(SDLK_ESCAPE)) {
			sound::PlayChunk(-1, Media.menuenter, 0);
			closed = true;
		} else if (Keyboard.Pressed(SDLK_RETURN) || Keyboard.Pressed(SDLK_SPACE) || Config.nolimit) {
			sound::PlayChunk(-1, Media.menuenter, 0);
			if (!result.empty()) {
				closed = true;
				return;
			}
			openscreen(new race(replay.level, &replay, [this](game &Game, bool completed) {
				result = completed && Game.t > 0.004 ? timestring(Game.t) : "FINISHED REPLAY";
				if (Config.nolimit) printf("%s\n", result.c_str());
			}));
		}
	}

	void draw() {
		Graphics.clear(0.0, 0.0, 0.0); // Want black background

		const std::string &level = Players.levels[replay.level].name;
		Font.WriteString(level, Window.width/2-20*(int)level.size(), Window.height/2-120, 40);
		Font.WriteString(replay.name, Window.width/2-15*(int)replay.name.size(), Window.height/2-70, 30);
		Font.WriteString(result, Window.width/2-15*(int)result.size(), Window.height/2+70, 30);
	}

private:
	recording replay;
	std::string result; // empty until it has been shown
};

screen *newreplay(const std::string &file) {
	return new replayscreen(file);
}
