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

#include "window.h"

#include <stdio.h>
#include <math.h>

#include "gl.h"
#include "config.h"
#include "graphics.h"
#include "path.h"

extern config Config;
extern graphics Graphics;
extern path *Path;

// The size from Config, or that of the desktop if there is none
static void wantedsize(int display, int *w, int *h) {
	SDL_DisplayMode desktop;
	*w = Config.reswidth;
	*h = Config.resheight;
	if ((!*w || !*h) && SDL_GetDesktopDisplayMode(display, &desktop) == 0) {
		*w = desktop.w;
		*h = desktop.h;
	}
}

bool window::OpenWindow() {
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
#ifdef BLOBOATS_GLES2
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif

	int w = 800, h = 600;
#ifndef __EMSCRIPTEN__
	SDL_Rect area;
	wantedsize(0, &w, &h);
	if (SDL_GetDisplayUsableBounds(0, &area) == 0) {
		w = SDL_min(w, area.w);
		h = SDL_min(h, area.h);
	}
#endif
	win = SDL_CreateWindow("Bloboats", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
		SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
	if (!win) return false;

	context = SDL_GL_CreateContext(win);
	if (!context) return false;

#ifdef BLOBOATS_GLES2
	if (!gles2_init()) return false;
#endif

	vsync = !Config.nolimit && SDL_GL_SetSwapInterval(1) == 0;
	if (Config.nolimit) SDL_GL_SetSwapInterval(0);

#ifndef __EMSCRIPTEN__
	if (SDL_Surface *icon = Graphics.LoadPicture( Path->data("images/icon.png") )) {
		SDL_SetWindowIcon(win, icon);
		Graphics.FreePicture(icon);
	}
	ApplyMode();
#endif
	Resized();
	return true;
}

void window::CloseWindow() {
	if (context) SDL_GL_DeleteContext(context);
	if (win) SDL_DestroyWindow(win);
	context = 0;
	win = 0;
}

void window::ApplyMode() {
	if (!Config.fullscreen) {
		SDL_SetWindowFullscreen(win, 0);
		resizing = true;
		tries = 0;
		started = SDL_GetTicks();
		Update();
		return;
	}
	resizing = false;

	int display = Display(), w, h;
	wantedsize(display, &w, &h);

	SDL_DisplayMode desktop, mode, want = {0, w, h, 0, 0};
	Uint32 kind = SDL_WINDOW_FULLSCREEN_DESKTOP;
	if (SDL_GetDesktopDisplayMode(display, &desktop) == 0 && (w != desktop.w || h != desktop.h) &&
	    SDL_GetClosestDisplayMode(display, &want, &mode)) {
		SDL_SetWindowDisplayMode(win, &mode); // switches at once if in such a mode already
		kind = SDL_WINDOW_FULLSCREEN;
	}
	if (SDL_SetWindowFullscreen(win, kind) != 0) {
		fprintf (stderr, "Couldn't change screen mode: %s\n", SDL_GetError());
		Config.fullscreen = (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN) != 0;
	}
	Resized();
}

// Window managers take their time, and ignore a new size for windows that are
// still fullscreen or maximized. After fullscreen, even the free space on the
// desktop may be that of the old mode for a while. So this goes on until the
// size is right, and for a second at least.
void window::Update() {
	int w, h;
	SDL_GL_GetDrawableSize(win, &w, &h);
	if (w != drawnw || h != drawnh) Resized();

	if (!resizing) return;

	Uint32 flags = SDL_GetWindowFlags(win);
	Uint32 now = SDL_GetTicks();
	if (now-started > 3000) { // some never allow it
		resizing = false;
		Config.fullscreen = (flags & SDL_WINDOW_FULLSCREEN) != 0;
		return;
	}
	if (flags & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MINIMIZED)) return;
	if (flags & SDL_WINDOW_MAXIMIZED) {
		SDL_RestoreWindow(win);
		return;
	}

	// It has to fit between the panels of the desktop, with its frame.
	int display = Display(), wantw, wanth;
	int top = 0, left = 0, bottom = 0, right = 0;
	SDL_Rect area = {0, 0, 0, 0};
	wantedsize(display, &wantw, &wanth);
	bool known = SDL_GetDisplayUsableBounds(display, &area) == 0;
	SDL_GetWindowBordersSize(win, &top, &left, &bottom, &right);
	if (known) {
		area.x += left;
		area.y += top;
		area.w -= left+right;
		area.h -= top+bottom;
		wantw = SDL_min(wantw, area.w);
		wanth = SDL_min(wanth, area.h);
	}

	SDL_Rect want = {area.x+(area.w-wantw)/2, area.y+(area.h-wanth)/2, wantw, wanth};
	if (!SDL_RectEquals(&want, &asked)) tries = 0;
	asked = want;

	SDL_GetWindowSize(win, &w, &h);
	if (tries > 0 && w == wantw && h == wanth) {
		if (now-started > 1000) resizing = false;
		return;
	}
	if (tries > 0 && now-lasttry < 250) return;
	lasttry = now;

	// Windows at an edge of the screen can be maximized in one direction only,
	// which SDL doesn't tell. This frees them.
	if (tries++ == 1) {
		SDL_MaximizeWindow(win);
		return;
	}

	SDL_SetWindowSize(win, wantw, wanth);
	if (known) SDL_SetWindowPosition(win, want.x, want.y);
}

int window::Display() const {
	int display = SDL_GetWindowDisplayIndex(win);
	return display < 0 ? 0 : display;
}

void window::Size(int *w, int *h) const {
	SDL_GetWindowSize(win, w, h);
}

void window::ToggleFullscreen() {
	Config.fullscreen = !Config.fullscreen;
	ApplyMode();
}

void window::Iconify() {
	SDL_MinimizeWindow(win);
}

void window::Resized() {
	int w, h, pw, ph;
	SDL_GetWindowSize(win, &w, &h);
	SDL_GL_GetDrawableSize(win, &pw, &ph);
	if (w <= 0 || h <= 0) return;
	drawnw = pw;
	drawnh = ph;

	double scale = fmin(1.0, fmin(w/800.0, h/600.0));
	width = (int)lround(w/scale);
	height = (int)lround(h/scale);

	glViewport(0, 0, pw, ph);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(0, width, 0, height, -1, 1);
	glMatrixMode(GL_MODELVIEW);
}

void window::Swap() {
#ifdef BLOBOATS_GLES2
	gles2_flush();
#endif
	SDL_GL_SwapWindow(win);
}

void window::Center(double cx, double cy) {
	centerx = cx;
	centery = cy;
}

vec window::frommouse(int x, int y) {
	int w, h;
	SDL_GetWindowSize(win, &w, &h);
	return vec(((double)x/w - 0.5)*showx + centerx, (0.5 - (double)y/h)*showy + centery);
}

void window::Viewarea(double x, double y) {
	showx = x;
	showy = y;
	r = sqrt((x*x+y*y)/4);
}
