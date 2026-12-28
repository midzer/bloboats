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

#include "SDL.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include "web.h"
#endif

#include "keyboard.h"
#include "window.h"
#include "graphics.h"
#include "font.h"

#include "menu.h"
#include "race.h"
#include "players.h"
#include "config.h"
#include "water.h"
#include "sound.h"
#include "path.h"
#include "media.h"
#include "screen.h"


graphics Graphics;
window Window;
keyboard Keyboard;
config Config;
path *Path;
media Media;
water Water;
players Players;


// this system uses metric system, positive y means upwards, positive x means right


font Font;
font Font_bl; // no outline

static std::vector<screen*> screens;
static bool changed = false; // another screen is on top
static bool quitting = false;
static bool visible = true;

static const int MAXCATCHUP = 100; // ms: slower computers get a slower game

void openscreen(screen *s) {
	screens.push_back(s);
	changed = true;
}

void savesettings() {
	Players.save();
	Config.save();
}

static void handle(const SDL_Event &event) {
	switch (event.type) {
		case SDL_QUIT:
#ifndef __EMSCRIPTEN__ // there, leaving the page is all it takes
			quitting = true;
#endif
		break;
		case SDL_KEYDOWN: {
			SDL_Keycode key = event.key.keysym.sym;
			if (event.key.repeat) break;
#ifndef __EMSCRIPTEN__
			if (key == SDLK_RETURN && (event.key.keysym.mod & KMOD_ALT)) {
				Window.ToggleFullscreen();
				break;
			}
			Keyboard.Event(key, true);
			if (Keyboard.Hold(SDLK_ESCAPE) && Keyboard.Hold(SDLK_F10)) quitting = true;
			else if (Keyboard.Hold(SDLK_ESCAPE) && Keyboard.Hold(SDLK_LCTRL)) Window.Iconify();
#else
			Keyboard.Event(key, true);
#endif
		} break;
		case SDL_KEYUP:
			Keyboard.Event(event.key.keysym.sym, false);
		break;
		case SDL_TEXTINPUT:
			Keyboard.Text(event.text.text);
		break;
		case SDL_WINDOWEVENT:
			switch (event.window.event) {
				case SDL_WINDOWEVENT_SIZE_CHANGED:
					Window.Resized();
				break;
				case SDL_WINDOWEVENT_FOCUS_LOST:
					Keyboard.ReleaseAll();
				break;
				case SDL_WINDOWEVENT_MINIMIZED:
				case SDL_WINDOWEVENT_HIDDEN:
					visible = false;
					if (!screens.empty()) screens.back()->hidden();
				break;
				case SDL_WINDOWEVENT_RESTORED:
				case SDL_WINDOWEVENT_SHOWN:
				case SDL_WINDOWEVENT_EXPOSED:
					visible = true;
				break;
			}
		break;
	}
}

// Removes closed screens and tells the one on top. False if none is left.
static bool settle() {
	while (!screens.empty()) {
		for (size_t i=screens.size(); i-- > 0; ) {
			if (!screens[i]->closed) continue;
			delete screens[i];
			screens.erase(screens.begin()+i);
			changed = true;
		}
		if (!changed) return true;
		changed = false;
		Keyboard.Forget(); // a key must not count in two screens
		if (!screens.empty()) screens.back()->shown(); // which may close or open one
	}
	return false;
}

static void frame() {
	static double time = 0; // ms not yet played
	static Uint64 before = SDL_GetPerformanceCounter();

	SDL_Event event;
	while (SDL_PollEvent(&event)) handle(event);

	Uint64 now = SDL_GetPerformanceCounter();
	time += (now-before)*1000.0/SDL_GetPerformanceFrequency();
	before = now;
	if (time > MAXCATCHUP) time = MAXCATCHUP;

	screen *top = screens.back();

	// Without a speed limit, races run a hundred steps between two pictures.
	if (Config.nolimit && top->interval() < 10) time = 100*top->interval();

	while (!quitting && time >= top->interval()) {
		time -= top->interval();
		Keyboard.Tick(top->interval());
		top->tick();
		if (!settle()) {
			quitting = true;
			return;
		}
		if (screens.back() != top) {
			top = screens.back();
			time = 0;
		}
	}
	if (quitting) return;

#ifdef __EMSCRIPTEN__
	web_touchkeys(top->touchkeys());
#endif

#ifndef __EMSCRIPTEN__
	Window.Update();
#endif

	if (visible) {
		top->draw();
		Window.Swap();
	}

#ifndef __EMSCRIPTEN__
	if (!visible) SDL_Delay(20);
	else if (!Window.vsync && !Config.nolimit) SDL_Delay(5);
#endif
}

static void finish() {
	savesettings();
	while (!screens.empty()) {
		delete screens.back();
		screens.pop_back();
	}
	Media.FreeStuff();
	sound::Stop();
	Window.CloseWindow();
	SDL_Quit();
}

static void usage() {
	printf("Bloboats\n");
	printf("By Markus Kettunen <makegho@blobtrox.net>\n");
	printf("\n");
	printf("See file \"copying.txt\" for license.\n");
	printf("\n");
	printf("Usage: bloboats [flags] [replay file]\n");
	printf("\n");
	printf("Possible flags:\n");
	printf("  --nosound disables sounds\n");
	printf("  --sound enables sounds\n");
	printf("  --windowed or -w enables windowed mode\n");
	printf("  --fullscreen or -f enables fullscreen mode\n");
	printf("  --resolution=NxM changes resolution to NxM\n");
	printf("  --nolimit disables some speed limitations\n");
	printf("  --help prints this help\n");
}

int main(int argc, char *argv[]) {

	printf("Bloboats version 1.1.0, Copyright (C) 2006, 2010 Markus Kettunen\n");
	printf("Bloboats comes with ABSOLUTELY NO WARRANTY; for details check\n");
	printf("file \"copying.txt\".\n");
	printf("This is free software, and you are welcome to redistribute it\n");
	printf("under certain conditions; check file \"copying.txt\" for details.\n");
	printf("\n");

	// config directories
	static path thepath;
	Path = &thepath;
	Path->prepare();

	Config.load();

	std::string replay;

	for (int i=1; i<argc; i++) {
		std::string arg = argv[i];

		if (arg == "--nosound") Config.sounds = false;
		else if (arg == "--sound") Config.sounds = true;
		else if (arg == "--fullscreen" || arg == "-f") Config.fullscreen = true;
		else if (arg == "--windowed" || arg == "-w") Config.fullscreen = false;
		else if (arg == "--nolimit") Config.nolimit = true;
		else if (arg.compare(0, 13, "--resolution=") == 0) {
			int w, h;
			if (sscanf(arg.c_str(), "--resolution=%dx%d", &w, &h) != 2 || w <= 0 || h <= 0 || w > 65535 || h > 65535) {
				fprintf (stderr, "Resolution flag takes two integer parameters: --resolution=NxM\n");
				fprintf (stderr, "Example: --resolution=1280x800\n");
				return 1;
			}
			Config.reswidth = w;
			Config.resheight = h;
		}
		else if (arg == "--help" || arg == "-h" || arg == "-?" || arg == "?" || arg == "/?" || arg == "/h") {
			usage();
			return 0;
		}
		else if (Path->exists(arg)) replay = arg;
		else {
			fprintf (stderr, "Couldn't open file \"%s\". Critical.\n", argv[i]);
			return 1;
		}
	}

	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		fprintf (stderr, "Couldn't init SDL: %s\n", SDL_GetError());
		return 1;
	}

	if (!Window.OpenWindow()) {
		fprintf (stderr, "Couldn't set screen mode: %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}
	SDL_StopTextInput(); // only while entering names

	if (Config.sounds && sound::Start()) Media.LoadStuff();

	Font.Initialize(FONT_BIG);
	Font_bl.Initialize(FONT_BL);

	Players.load();

	if (!replay.empty()) openscreen(newreplay(replay));
	else openscreen(newmainmenu());

	if (settle()) {
#ifdef __EMSCRIPTEN__
		web_start();
		emscripten_set_main_loop(frame, 0, 0);
		return 0;
#else
		while (!quitting) frame();
#endif
	}

	finish();
	return 0;
}
