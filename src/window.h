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

#ifndef _WINDOW_H_
#define _WINDOW_H_

#include "SDL.h"
#include "vec.h"

class window
{
	public:
		bool OpenWindow(); // as Config says
		void CloseWindow();

		void ApplyMode(); // after a change of the resolution or fullscreen in Config
		void Update(); // once per picture, as such a change takes some time
		void ToggleFullscreen();
		void Iconify();
		void Resized(); // finds out the new size
		void Swap();

		int Display() const; // the number of the monitor
		void Size(int *w, int *h) const; // as resolutions count it

		void Center(double cx, double cy);
		void Viewarea(double x, double y);
		vec frommouse(int x, int y); // metres

		// The units of all drawing. These are pixels, unless the window is smaller
		// than 800 x 600: the menus need that much, so everything shrinks then.
		int width = 800;
		int height = 600;

		// in metres
		double centerx = 0, centery = 0;
		double showx = 1, showy = 1;

		float r = 1; // radius of the circle around the visible area

		bool vsync = false;

	private:
		SDL_Window *win = 0;
		SDL_GLContext context = 0;

		int drawnw = 0, drawnh = 0; // the size Resized() has found

		bool resizing = false; // the window doesn't have the size from Config yet
		SDL_Rect asked = {0, 0, 0, 0};
		int tries = 0; // to get this
		Uint32 started = 0, lasttry = 0;
};

#endif
