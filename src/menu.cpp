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

#include "menu.h"

#include <math.h>
#include <stdlib.h>
#include <dirent.h>
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "SDL.h"

#include "config.h"
#include "font.h"
#include "game.h"
#include "graphics.h"
#include "keyboard.h"
#include "media.h"
#include "menutext.h"
#include "path.h"
#include "players.h"
#include "race.h"
#include "sound.h"
#include "window.h"
#include "models/canvas.h"

#ifdef __EMSCRIPTEN__
#include "web.h"
#endif

using std::string;
using std::vector;

extern path *Path;
extern media Media;
extern graphics Graphics;
extern window Window;
extern keyboard Keyboard;
extern font Font;
extern config Config;
extern players Players;

// ---------------------------------------------------------------------------
// What all menus share

static void playselect() {
	sound::PlayChunk(-1, Media.menuselect, 0);
}

static void playenter() {
	sound::PlayChunk(-1, Media.menuenter, 0);
}

void selectmusic(int i) {
	if (i<0 || i >= NUM_MUSIC || Config.music == i) return;
	Config.music = i;
	Media.PlayMusic(i);
}

enum colour { GREEN, YELLOW, RED, GREY, WHITE };

static void setcolour(int c) {
	static const float rgb[][3] = {{0.6,1.0,0.6}, {1.0,1.0,0.6}, {1.0,0.6,0.6}, {0.6,0.6,0.6}, {1.0,1.0,1.0}};
	glColor4f(rgb[c][0], rgb[c][1], rgb[c][2], 1.0);
}

static int colouroftime(int level, float time) {
	const levelinfo &lev = Players.levels[level];
	return time <= lev.rank[0] ? GREEN : time <= lev.rank[1] ? YELLOW : RED;
}

// The flag in the background, common to all menus
static std::unique_ptr<canvas> blobcanvas;
static double canvt = 0;
static double canvalpha = 0;

static void canvasphys() {
	for (int i=0; i<2; i++) {
		blobcanvas->settime(canvt);
		blobcanvas->springs_act(dt);
		blobcanvas->update(dt);
		blobcanvas->particles_act(dt, NULL, 0, canvt);

		canvt += dt;
	}

	if (canvalpha < 0.9) canvalpha += 0.0015;
}

static void drawcanvas() {
	Graphics.clear(0.225, 0.225, 0.625); // only visible when in no-decoration mode

	Window.Viewarea(75, 50); // m
	Window.Center(0, 0); // m

	if (Config.decoration == DEC_FULL) {
		glDisable(GL_BLEND);
		glDisable(GL_TEXTURE_2D);

		glBegin(GL_QUADS);
		glColor3f(0.35, 0.35, 0.75);
		glVertex2f(0,0);
		glVertex2f(Window.width,0);
		glColor3f(0.1, 0.1, 0.5);
		glVertex2f(Window.width,Window.height);
		glVertex2f(0,Window.height);
		glEnd();

		glEnable(GL_TEXTURE_2D);
		glEnable(GL_BLEND);

		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glColor4f(1.0, 1.0, 1.0, canvalpha);
		blobcanvas->display();
		glColor4f(1.0, 1.0, 1.0, 1.0);
	}

	string name = "-", tuxes = "-";
	if (const player *p = Players.current()) {
		int found = 0;
		for (Uint32 bits = p->tuxfound & ALL_TUX; bits; bits >>= 1) found += bits & 1;
		name = p->name;
		tuxes = std::to_string(found)+"/6";
	}
	Font.WriteString(name, Window.width - (int)name.size()*30-10, 10.0, 30);
	Font.WriteString(tuxes, Window.width - (int)tuxes.size()*30-10, 40.0, 30);
}

// A list to choose from
class menu : public screen {
public:
	// The first line is at `top` above the middle of the window.
	menu(float top, float distance = 45) : top(top), distance(distance) {}

	void tick();
	void draw();
	void shown() { highlight(); }

protected:
	virtual void chosen(int i) = 0; // Return on item[i]
	virtual void escaped() { closed = true; }
	virtual void keys() {} // others
	virtual int colourof(int i) { return WHITE; }

	virtual void moved(int by) {} // selection has changed by one or to the other end
	virtual void moveanimation() {}

	void add(const string &text) { item.push_back(menutext(text)); }
	int items() const { return item.size(); }
	void highlight(); // without animation

	vector<menutext> item;
	int first = 1; // there is a title before
	int selection = 1;

	float top, distance;
};

static float closeness(int a, int b) {
	return exp(-2.5*abs(a-b));
}

void menu::highlight() {
	for (int i=first; i<items(); i++) item[i].sel = item[i].target = closeness(selection, i);
}

void menu::tick() {
	canvasphys();

	int by = (Keyboard.Pressed(SDLK_DOWN) != 0) - (Keyboard.Pressed(SDLK_UP) != 0);
	if (by) {
		playselect();
		int old = selection;
		selection += by;
		if (selection < first) selection = items()-1;
		if (selection >= items()) selection = first;
		moved(selection-old);
	}

	for (int i=first; i<items(); i++) {
		item[i].target = closeness(selection, i);
		item[i].act();
	}
	moveanimation();

	if (Keyboard.Pressed(SDLK_RETURN)) {
		playenter();
		chosen(selection);
	} else if (Keyboard.Pressed(SDLK_ESCAPE)) {
		playenter();
		escaped();
	} else keys();
}

void menu::draw() {
	drawcanvas();
	float y = Window.height/2.0-top;
	for (int i=0; i<items(); i++) {
		setcolour(colourof(i));
		item[i].display(y);
		y += distance;
	}
	setcolour(WHITE);
}

// A long list that moves, while the selected line stays in the middle. At either
// end it goes on with the other.
class scrollmenu : public menu {
public:
	scrollmenu(float distance, float slowness) : menu(60, distance), slowness(slowness) {}

	void draw();

protected:
	virtual void drawextra(int i, float y) {}

	void moved(int by) {
		moves.push_back({(float)(by*distance), 1.0f, abs(by) > 1 ? slowness : 0.02f});
	}
	void moveanimation() {
		for (size_t i=0; i<moves.size(); i++) moves[i].left -= moves[i].step;
		while (!moves.empty() && moves[0].left <= 0) moves.erase(moves.begin());
	}

	void setitems(const string &title, const vector<string> &lines) {
		item.clear();
		add(title);
		for (size_t i=0; i<lines.size(); i++) add(lines[i]);
		add("BACK");
	}

private:
	struct move {
		float distance;
		float left; // 1 to 0
		float step;
	};
	vector<move> moves;
	float slowness;
};

void scrollmenu::draw() {
	drawcanvas();

	float y = Window.height/2.0-top - (selection-1)*distance;
	for (size_t i=0; i<moves.size(); i++) {
		if (moves[i].left > 0) y += moves[i].distance/2.0*(1-cos(3.14159*moves[i].left));
	}

	for (int i=0; i<items(); i++, y += distance) {
		if (y < -60 || y > Window.height+60) continue;
		drawextra(i, y);
		setcolour(colourof(i));
		item[i].display(y);
	}
	setcolour(WHITE);
}

// Yes or no
class question : public menu {
public:
	// The answer is 1 for yes, 0 for no and `escape` for Escape.
	question(const string &text, bool preset, int escape, std::function<void(int)> answered, float top = 60) :
		menu(top), escape(escape), answered(answered)
	{
		add(text);
		add("YES");
		add("NO");
		selection = preset ? 1 : 2;
	}

private:
	void answer(int a) {
		closed = true;
		answered(a);
	}
	void chosen(int i) { answer(i == 1); }
	void escaped() { answer(escape); }
	void keys() {
		if (Keyboard.Pressed(SDLK_y)) {
			playenter();
			answer(1);
		} else if (Keyboard.Pressed(SDLK_n)) {
			playenter();
			answer(0);
		}
	}

	int escape;
	std::function<void(int)> answered;
};

// Asks for a name
class nameinput : public menu {
public:
	// Goes on asking until `entered` returns true.
	nameinput(const string &title, size_t maxlen, const string &without, std::function<bool(const string&)> entered) :
		menu(40), maxlen(maxlen), without("`"+without), entered(entered)
	{
		add(title);
		add("");
		SDL_StartTextInput();
#ifdef __EMSCRIPTEN__
		web_asktext(title.c_str()+1, maxlen);
#endif
	}
	~nameinput() {
		SDL_StopTextInput();
#ifdef __EMSCRIPTEN__
		web_asktext("", 0);
#endif
	}

	void tick() {
		canvasphys();
		string &text = item[1].text;

#ifdef __EMSCRIPTEN__
		string answer;
		int done = web_gettext(&answer);
		if (done) {
			text.clear();
			append(answer);
			if (done < 0) {
				playenter();
				closed = true;
			} else enter();
			return;
		}
#endif

		if (Keyboard.Pressed(SDLK_BACKSPACE)) {
			playselect();
			if (!text.empty()) text.erase(text.size()-1);
		}
		if (!Keyboard.Typed().empty()) {
			playselect();
			append(Keyboard.Typed());
		}

		if (Keyboard.Pressed(SDLK_RETURN)==1) enter();
		else if (Keyboard.Pressed(SDLK_ESCAPE)==1) {
			playenter();
			closed = true;
		}
	}

private:
	void append(const string &s) {
		string &text = item[1].text;
		for (char ch : s) {
			if (ch >= 'a' && ch <= 'z') ch += 'A'-'a';
			if (font::has(ch) && without.find(ch) == string::npos && text.size() < maxlen) text += ch;
		}
	}
	void enter() {
		playenter();
		if (!item[1].text.empty() && entered(item[1].text)) closed = true;
#ifdef __EMSCRIPTEN__
		else web_asktext(item[0].text.c_str()+1, maxlen);
#endif
	}
	void chosen(int) {}

	size_t maxlen;
	string without; // these characters
	std::function<bool(const string&)> entered;
};

// ---------------------------------------------------------------------------
// Players

class selectplayer : public menu {
public:
	selectplayer(std::function<void()> selected) : menu(140), selected(selected) {
		add("*SELECT PLAYER:");
		for (int i=0; i<MAXPLAYERS; i++) add("");
		add("BACK");
		if (Config.currentplayer >= 0) selection = Config.currentplayer+1;
	}

	void shown() {
		for (int i=0; i<MAXPLAYERS; i++) {
			const player &p = Players.Player[i];
			item[i+1].text = p.inuse ? p.name : "ENTER NAME";
		}
		highlight();
	}

	const char *touchkeys() { return "delete"; }

private:
	void chosen(int i) {
		int num = i-1;
		if (num >= MAXPLAYERS) closed = true;
		else if (Players.Player[num].inuse) {
			Config.currentplayer = num;
			closed = true;
			if (selected) selected();
		} else openscreen(new nameinput("*ENTER NAME:", NICK_MAXLEN, "", [num](const string &name) {
			if (name == "IDDQD") { // cheat
				sound::PlayChunk(-1, Media.roarr, 0);
				Players.cheatmode = true;
				return true;
			}
			for (const player &p : Players.Player) if (p.inuse && p.name == name) return false;
			Players.setname(num, name);
			savesettings();
			return true;
		}));
	}

	void keys() {
		int num = selection-1;
		if (!Keyboard.Pressed(SDLK_DELETE) && !Keyboard.Pressed(SDLK_BACKSPACE) && !Keyboard.Pressed(SDLK_d)) return;
		if (num >= MAXPLAYERS || !Players.Player[num].inuse) return;

		openscreen(new question("DELETE \""+Players.Player[num].name+"\"?", false, 0, [num](int yes) {
			if (!yes) return;
			Players.erase(num);
			savesettings();
		}, 40));
	}

	std::function<void()> selected;
};

// ---------------------------------------------------------------------------
// Scores

class scoreboard : public menu {
public:
	scoreboard(int level) : menu(0), level(level) {
		add("");
		add("BACK");
	}

	void tick() {
		canvasphys();

		int by = (Keyboard.Pressed(SDLK_RIGHT) != 0) - (Keyboard.Pressed(SDLK_LEFT) != 0);
		if (by) {
			int levels = Players.levels.size();
			playselect();
			level = (level+by+levels)%levels;
		}
		if (Keyboard.Pressed(SDLK_RETURN) || Keyboard.Pressed(SDLK_ESCAPE)) {
			playenter();
			closed = true;
		}
	}

	void draw() {
		drawcanvas();

		const levelinfo &lev = Players.levels[level];
		const player *p = Players.current();
		const float s = 15.0;
		const float x = Window.width/2-312;

		for (int i=0; i<TIMES; i++) {
			float y = Window.height/2-160+30*i;

			setcolour(WHITE);
			Font.WriteString( (i<9 ? " " : "")+std::to_string(i+1)+".", x, y, s+0.5 );

			entry(lev.times[i] < NOTIME, lev.times[i], lev.nicks[i], x+3*s, y, s);

			double own = p ? p->times[level][i] : 0;
			entry(own > 0.008, own, p ? p->name : "", x+23*s, y, s);
		}
		setcolour(WHITE);

		item[0].text = lev.name;
		item[0].display(Window.height/2-200);
		item[1].sel = 1.0;
		item[1].display(Window.height/2+200);
	}

private:
	void entry(bool exists, double time, const string &nick, float x, float y, float s) {
		setcolour(exists ? colouroftime(level, time) : WHITE);
		Font.WriteString( exists ? timestring(time) : "-", x, y, s+0.5 );
		Font.WriteString( exists ? nick : "-", x+8*s, y, s+0.5 );
	}
	void chosen(int) {}

	int level;
};

static vector<string> levelnames() {
	vector<string> names;
	for (const levelinfo &lev : Players.levels) names.push_back(lev.name);
	return names;
}

class allhigh : public scrollmenu {
public:
	allhigh() : scrollmenu(80, 0.007) {
		setitems("*SCOREBOARD", levelnames());
	}

private:
	void chosen(int i) {
		if (i == items()-1) closed = true;
		else openscreen(new scoreboard(i-1));
	}
	int colourof(int i) {
		return i >= 1 && i < items()-1 ? Players.lock(i-1) : WHITE;
	}
	void drawextra(int i, float y) {
		if (i < 1 || i >= items()-1) return;
		const levelinfo &lev = Players.levels[i-1];
		string best = "-";
		if (lev.times[0] < NOTIME) best = lev.nicks[0]+" "+timestring(lev.times[0]);
		setcolour(colouroftime(i-1, lev.times[0]));
		Font.WriteString(best, Window.width/2-10*(int)best.size(), y+20, 23);
	}
};

// ---------------------------------------------------------------------------
// Replays

class recordlist : public scrollmenu {
public:
	recordlist() : scrollmenu(45, 0.01) {
		vector<string> names;
		if (DIR *dir = opendir( Path->priv("records").c_str() )) {
			while (dirent *p = readdir(dir)) {
				string n = p->d_name;
				if (n.size() <= 4 || n.compare(n.size()-4, 4, ".brc") != 0 || n == "last.brc") continue;
				names.push_back(n.substr(0, n.size()-4));
			}
			closedir(dir);
		}
		std::sort(names.begin(), names.end());
		setitems("*SELECT RECORD", names);
	}

	const char *touchkeys() { return "delete"; }

private:
	string file(int i) { return "records/"+item[i].text+".brc"; }

	void chosen(int i) {
		if (i == items()-1) closed = true;
		else openscreen(newreplay( Path->priv(file(i)) ));
	}

	void keys() {
		if (!Keyboard.Pressed(SDLK_DELETE) && !Keyboard.Pressed(SDLK_BACKSPACE) && !Keyboard.Pressed(SDLK_d)) return;
		if (selection == items()-1) return;

		playenter();
		openscreen(new question("*DELETE RECORD?", false, 0, [this](int yes) {
			if (!yes) return;
			Path->remove(file(selection));
			item.erase(item.begin()+selection);
			if (selection == items()-1 && selection > 1) selection--;
		}));
	}
};

// ---------------------------------------------------------------------------
// Playing

class levelstats : public menu {
public:
	levelstats(int level, std::function<void(int)> left) : menu(125), level(level), left(left) {
		add("");
		for (const char *s : {"PLAY", "PLAY NEXT", "REPLAY LAST", "SAVE REPLAY", "SCOREBOARD", "BACK"}) add(s);
		settitle();
	}

	void draw() {
		menu::draw();
		if (message == MSG_NOTHING) return;

		string s = timestring(time);
		if (message == MSG_RECORD) s = "TOP SCORE: "+s;
		if (message == MSG_TOPTEN) s = "HIGH SCORE: "+s;
		if (message == MSG_FAILED) s = "YOU FAILED";

		setcolour(message == MSG_FAILED ? WHITE : colouroftime(level, time));
		Font.WriteString(s, Window.width/2-15*(int)s.size(), Window.height/2+180, 30 );
		setcolour(WHITE);
	}

private:
	enum { PLAY = 1, NEXT, REPLAY, SAVE, SCORES, BACK };

	void settitle() {
		item[0].text = "*"+Players.levels[level].name;
	}

	// GREY if there is none, RED if locked
	int nextlevel() {
		if (level+1 >= (int)Players.levels.size()) return GREY;
		int missing = 0;
		for (int i=0; i<=level; i++) if (!Players.played(i)) missing++;
		if (missing >= 3) return RED;
		return Players.played(level+1) ? GREEN : YELLOW;
	}

	int colourof(int i) {
		if (i == PLAY) return Players.played(level) ? GREEN : YELLOW;
		if (i == NEXT) return nextlevel();
		if ( (i == REPLAY || i == SAVE) && !lastrecord ) return GREY;
		if (i == SCORES) {
			const player *p = Players.current();
			return p && p->times[level][0] > 0.005 ? colouroftime(level, p->times[level][0]) : RED;
		}
		return WHITE;
	}

	void escaped() {
		closed = true;
		left(level);
	}

	void chosen(int i) {
		switch (i) {
			case PLAY:
				message = MSG_NOTHING;
				openscreen(newrace(level, [this](int msg, double t) {
					message = msg;
					time = t;
					lastrecord = true;
					if (message != MSG_FAILED && !offered && nextlevel() == YELLOW) {
						offered = true;
						selection = NEXT;
					}
				}));
			break;
			case NEXT:
				if (nextlevel() == RED || nextlevel() == GREY) break;
				level++;
				settitle();
				message = MSG_NOTHING;
				lastrecord = false;
				offered = false;
				selection = PLAY;
				highlight();
			break;
			case REPLAY:
				if (lastrecord) openscreen(newreplay( Path->priv("records/last.brc") ));
			break;
			case SAVE:
				if (lastrecord) openscreen(new nameinput("*FILE NAME:", 20, "/\\:?\"", [](const string &name) { return saverecord(name); }));
			break;
			case SCORES:
				openscreen(new scoreboard(level));
			break;
			case BACK:
				escaped();
			break;
		}
	}

	static void copyrecord(const string &file) {
		if (Path->copyfile(Path->priv("records/last.brc"), Path->priv(file))) Path->saved(file);
	}

	// returns whether the name will do
	static bool saverecord(const string &name) {
		if (name == "LAST" || name[0] == '.') return false;

		string file = "records/"+name+".brc";
		if (Path->exists(Path->priv(file))) {
			openscreen(new question("*OVERWRITE?", true, 0, [file](int yes) {
				if (yes) copyrecord(file);
			}));
		} else copyrecord(file);
		return true;
	}

	int level;
	std::function<void(int)> left; // gets the level of the last game

	int message = MSG_NOTHING; // about the last game
	double time = 0;
	bool lastrecord = false; // there is a recording of it
	bool offered = false; // to play the next level
};

class playgame : public scrollmenu {
public:
	playgame() : scrollmenu(45, 0.01) {
		setitems("*SELECT LEVEL", levelnames());
	}

private:
	int colourof(int i) {
		return i >= 1 && i < items()-1 ? Players.lock(i-1) : WHITE;
	}
	void chosen(int i) {
		if (i == items()-1) closed = true;
		else if (Players.lock(i-1) != 2) {
			openscreen(new levelstats(i-1, [this](int level) { selection = level+1; }));
		}
	}
};

// ---------------------------------------------------------------------------
// Options

class decoration : public menu {
public:
	decoration() : menu(62.5) {
		for (const char *s : {"*DECORATION?", "YES", "NO", "NEGATIVE"}) add(s);
		selection = 3-Config.decoration;
	}

private:
	void chosen(int i) {
		Config.decoration = 3-i;
		closed = true;
	}
};

#ifndef __EMSCRIPTEN__
class resolution : public menu {
public:
	resolution() : menu(156, 35) {
		add("*RESOLUTION:");

		int display = Window.Display(), w, h;
		Window.Size(&w, &h);
		bool found = false;
		SDL_DisplayMode mode;
		for (int i=0; i<SDL_GetNumDisplayModes(display) && sizes.size() < 10; i++) {
			if (SDL_GetDisplayMode(display, i, &mode) != 0) continue;
			std::pair<int,int> size(mode.w, mode.h);
			// Menu doesn't fit
			if (mode.w < 800 || mode.h < 600) continue;
			if (std::find(sizes.begin(), sizes.end(), size) != sizes.end()) continue; // other refresh rate

			sizes.push_back(size);
			add(std::to_string(mode.w)+" X "+std::to_string(mode.h));

			// the saved size, unless the window has another one of these
			bool real = mode.w == w && mode.h == h;
			if (real || (!found && mode.w == Config.reswidth && mode.h == Config.resheight)) selection = sizes.size();
			if (real) found = true;
		}
		add("");
		add("BACK");
	}

	void draw() {
		item[items()-2].text = Config.fullscreen ? "WINDOWED" : "FULLSCREEN";
		menu::draw();
	}

private:
	void chosen(int i) {
		if (i == items()-1) closed = true;
		else if (i == items()-2) Window.ToggleFullscreen();
		else {
			Config.reswidth = sizes[i-1].first;
			Config.resheight = sizes[i-1].second;
			Window.ApplyMode();
			closed = true;
		}
	}

	vector<std::pair<int,int>> sizes;
};
#endif

class pickkey : public menu {
public:
	pickkey(int key, const string &name) : menu(40), key(key) {
		add("*"+name+" KEY?");
		add(Keyboard.getkeyname(Config.keys[key]));
	}

	void shown() {}

	void tick() {
		canvasphys();
		SDL_Keycode pressed = Keyboard.AnyPressed();
		if (!pressed) return;
		playenter();
		if (pressed != SDLK_ESCAPE) Config.keys[key] = pressed;
		closed = true;
	}

private:
	void chosen(int) {}

	int key;
};

class controls : public menu {
public:
	controls() : menu(156, 33) {
		add("*CONTROLS");
		for (int i=0; i<KEYS; i++) add(name(i)); // in the order of the KEY_ values
		add("BACK");
	}

private:
	static const char *name(int key) {
		static const char *names[KEYS] = {
			"THRUST", "REVERSE", "C-CWISE", "CWISE", "JUMP", "TURN", "ZOOM IN", "ZOOM OUT", "PAUSE"
		};
		return names[key];
	}
	void chosen(int i) {
		if (i == items()-1) closed = true;
		else openscreen(new pickkey(i-1, name(i-1)));
	}
};

class soundoptions : public menu {
public:
	soundoptions() : menu(40) {
		add("*SOUND OPTIONS:");
		add("");
		add("");
		add("BACK");
	}

	void draw() {
		item[1].text = volume("MUSICVOL ", Config.musicvol);
		item[2].text = volume("SOUNDVOL ", Config.soundvol);
		menu::draw();
	}

private:
	static string volume(const char *name, int n) {
		return name+std::to_string(n)+(n < 10 ? " " : "");
	}
	void chosen(int i) {
		if (i == 3) closed = true;
	}
	void keys() {
		int by = (Keyboard.Pressed(SDLK_RIGHT) != 0) - (Keyboard.Pressed(SDLK_LEFT) != 0);
		if (!by) return;
		playselect();
		if (selection == 1) {
			Config.musicvol = std::min(10, std::max(0, Config.musicvol+by));
			sound::MusicVolume( (int)(12.8*Config.musicvol) );
		}
		if (selection == 2) {
			Config.soundvol = std::min(10, std::max(0, Config.soundvol+by));
			sound::ChannelVolume(-1, (int)(12.8*Config.soundvol) );
		}
	}
};

class options : public menu {
public:
	options() : menu(142.5) {
		add("*OPTIONS");
#ifdef __EMSCRIPTEN__
		add("FULLSCREEN");
#else
		add("RESOLUTION");
#endif
		for (const char *s : {"SHOW GHOST", "DECORATION", "CONTROLS", "SOUND OPTIONS", "BACK"}) add(s);
	}

private:
	void escaped() {
		Config.save();
		closed = true;
	}
	void chosen(int i) {
		switch (i) {
			case 1:
#ifdef __EMSCRIPTEN__
				web_togglefullscreen();
#else
				openscreen(new resolution);
#endif
			break;
			case 2:
				openscreen(new question("*SHOW GHOST?", Config.showghost, -1, [](int answer) {
					if (answer >= 0) Config.showghost = answer;
				}));
			break;
			case 3:
				openscreen(new decoration);
			break;
			case 4:
				openscreen(new controls);
			break;
			case 5:
				openscreen(new soundoptions);
			break;
			case 6:
				escaped();
			break;
		}
	}
};

// ---------------------------------------------------------------------------

class mainmenu : public menu {
public:
	mainmenu() : menu(60) {
		for (const char *s : {"PLAY GAME", "SELECT PLAYER", "VIEW RECORDS", "SCOREBOARD", "OPTIONS"}) add(s);
#ifndef __EMSCRIPTEN__
		add("QUIT");
#endif
		first = selection = 0;

		// Play music and set volumes
		if (Config.music < 0 || Config.music >= NUM_MUSIC) Config.music = 0;
		sound::MusicVolume( (int)(12.8*Config.musicvol) );
		sound::ChannelVolume(-1, (int)(12.8*Config.soundvol) );
		Media.PlayMusic(Config.music);

		SDL_ShowCursor(SDL_DISABLE);

		blobcanvas.reset(new canvas( vec(-10.0, 25.0), 30.0, 30.0*0.43, 15, 15, "images/bloboats.png" ));
	}
	~mainmenu() { blobcanvas.reset(); }

private:
	void quit(bool escquits) {
#ifndef __EMSCRIPTEN__
		openscreen(new question("*QUIT?", true, escquits, [this](int yes) { closed = yes; }, 40));
#endif
	}
	void escaped() { quit(true); }

	void chosen(int i) {
		switch (i) {
			case 0:
				if (Players.current()) openscreen(new playgame);
				else openscreen(new selectplayer([] { openscreen(new playgame); }));
			break;
			case 1:
				openscreen(new selectplayer(nullptr));
			break;
			case 2:
				openscreen(new recordlist);
			break;
			case 3:
				openscreen(new allhigh);
			break;
			case 4:
				openscreen(new options);
			break;
			case 5:
				quit(false);
			break;
		}
	}
};

screen *newmainmenu() {
	return new mainmenu;
}
