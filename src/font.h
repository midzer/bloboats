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

#ifndef _FONT_H_
#define _FONT_H_

#include <string>

#include "gl.h"

#define FONT_BIG 0
#define FONT_BL 1

const char big_ch[]="\"'(),-./0123456789:;=?@ABCDEFGHIJKLMNOPQRSTUVWXYZ`";

class font {
	public:
		void Initialize(int fonttype);

		static bool has(char ch); // whether there is a picture of it

		// Characters without a picture leave a gap.
		void WriteString(const std::string &str, float x, float y, float size);

		// To move or size each character: Begin, any number of WriteChar, End.
		// Unknown characters except spaces and underscores become a block.
		void Begin();
		void WriteChar(char ch, float x, float y, float size);
		void End();

	private:
		void quad(int picture, float x, float y, float size);

		GLuint texID = 0;

};

#endif
