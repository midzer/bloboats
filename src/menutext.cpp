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

#include "menutext.h"

#include <math.h>

#include "SDL.h"

#include "window.h"
#include "font.h"

extern window Window;
extern font Font;

menutext::menutext(const std::string &txt) : text(txt), sel(0.0), target(0.0) {
}

void menutext::act() {
	if (sel<target) sel+=0.02;
	if (sel>target) sel-=0.02;
}

void menutext::display(float y) {
	if (text.empty()) return;

	float f = cos(1.570796326*(1-sel));
	float size = 28+14*f*f;

	int len = text.length();
	int b = 0;

	if (text[0]=='*') {
		size+=15;
		b = 1;
		y-=15;
	}
	float x = Window.width/2 - size*(len-b-1)/2;

	float t = SDL_GetTicks()%6000000; // floats are too coarse for more

	Font.Begin();
	for (int j=0; j<len-b; j++) {
		float wavex = sin(t/300.0 - 40*j/3.0)*3;
		float wavey = cos(t/300.0 - 40*j/3.0)*7;
		float wavez = cos(t/800.0 - 40*j/3.0)*5;

		Font.WriteChar(text[j+b], x+f*wavex-size/2, y+f*wavey-size/2, size+f*wavez);
		x+=size;
	}
	Font.End();
}
