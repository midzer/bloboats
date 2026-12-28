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

#ifndef _GRAPHICS_H_
#define _GRAPHICS_H_

#include <map>
#include <string>

#include "SDL.h"

#include "gl.h"

class graphics
{
	public:
		SDL_Surface *LoadPicture(const std::string &file); // exits if it can't
		void FreePicture(SDL_Surface *picture);

		// between glBegin() and glEnd()
		void DrawTextured(float x1, float y1, float x2, float y2, float x3, float y3,
			float tx1, float ty1, float tx2, float ty2, float tx3, float ty3);
		void DrawSolid(float x1, float y1, float x2, float y2, float x3, float y3);
		void OutlineTriangle(float x1, float y1, float x2, float y2, float x3, float y3);

		// from metres to the units of the window, and back
		float projectx(double x);
		float projecty(double y);

		double backprojectx(float x);
		double backprojecty(float y);

		// Every picture is loaded once and kept until the end.
		GLuint texture(const std::string &filename);

		void clear(float r, float g, float b); // starts a new picture

		bool headless = false; // for tests: no textures

	private:
		std::map<std::string, GLuint> textures;
};

#endif
