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

#ifndef _SCREEN_H_
#define _SCREEN_H_

// Something that fills the window: a menu or a race. Screens lie on a stack and
// only the top one runs.

class screen {
public:
	virtual ~screen() {}

	virtual int interval() { return 10; } // ms between two calls of tick()
	virtual void tick() = 0;
	virtual void draw() = 0;

	virtual void shown() {} // on top, for the first time or again

	virtual void hidden() {} // the window can't be seen any more

	// Which keys to show on a touch screen: see web/touch.js.
	virtual const char *touchkeys() { return "menu"; }

	bool closed = false; // set to leave the screen
};

void openscreen(screen *s); // takes it over; it becomes active after tick()
void savesettings(); // and players

#endif
