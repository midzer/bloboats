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

#include "font.h"

#include <string.h>

#include "graphics.h"
#include "path.h"

extern graphics Graphics;
extern path *Path;

static const int big_num = sizeof(big_ch)-1;

// the number of each character's picture, or -1
static struct picturetable {
	signed char of[256];
	picturetable() {
		memset(of, -1, sizeof(of));
		for (int i=0; i<big_num; i++) of[(unsigned char)big_ch[i]] = i;
	}
} pictures;

void font::Initialize(int fonttype) {
	texID = Graphics.texture( Path->data(fonttype == FONT_BL ? "fonts/font2.png" : "fonts/font.png") );
}

bool font::has(char ch) {
	return pictures.of[(unsigned char)ch] >= 0;
}

void font::Begin() {
	glBindTexture(GL_TEXTURE_2D, texID);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glBegin(GL_QUADS);
}

void font::End() {
	glEnd();
}

void font::quad(int picture, float x, float y, float size) {
	float tx = (picture%8)/8.0f;
	float ty = (picture/8)/8.0f;
	const float ts = 1/8.0f;

	glTexCoord2f(tx, ty);
	glVertex2f(x, y);

	glTexCoord2f(tx+ts, ty);
	glVertex2f(x+size, y);

	glTexCoord2f(tx+ts, ty+ts);
	glVertex2f(x+size, y+size);

	glTexCoord2f(tx, ty+ts);
	glVertex2f(x, y+size);
}

void font::WriteString(const std::string &str, float x, float y, float size) {
	Begin();
	for (size_t i=0; i<str.size(); i++) {
		int picture = pictures.of[(unsigned char)str[i]];
		if (picture >= 0) quad(picture, x+i*size, y, size);
	}
	End();
}

void font::WriteChar(char ch, float x, float y, float size) {
	if (ch >= 'a' && ch <= 'z') ch += 'A'-'a';
	if (ch == '_' || ch == ' ') return;

	int picture = pictures.of[(unsigned char)ch];
	quad(picture >= 0 ? picture : big_num-1, x, y, size);
}
