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

#ifndef _WEB_H_
#define _WEB_H_

#include <string>
#include <vector>

// What only the web version needs. The other side is web/index.html and
// web/touch.js.

void web_start(); // before the main loop

// Files that are to stay are also kept in localStorage, by their name relative
// to the directory of the saved games.
void web_restore(const char *dir);
void web_keep(const char *name, const char *file);
void web_forget(const char *name);

// Downloads a file and hands it over with the number. It is empty if that fails.
void web_fetch(const char *url, int number, void (*done)(int number, std::vector<unsigned char> &&file));

void web_touchkeys(const char *mode); // which keys to show on a touch screen

// A text field for those without a keyboard. An empty title closes it.
void web_asktext(const char *title, int maxlen);
int web_gettext(std::string *text); // 1: entered, -1: cancelled, 0: nothing yet

void web_togglefullscreen();

#endif
