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

#ifndef _MENUTEXT_H_
#define _MENUTEXT_H_

#include <string>

// A line in a menu. It grows and waves the closer it is to the selected one.
// Titles start with an asterisk and are larger.

class menutext {
public:
	menutext(const std::string &txt = "");

	void act(); // every 10 ms
	void display(float y);

	std::string text;

	float sel;
	float target;
};

#endif
