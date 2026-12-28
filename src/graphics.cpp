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

#include "graphics.h"

#include <stdio.h>
#include <stdlib.h>

#include "window.h"

#include "../third_party/stb_image.h"

extern window Window;

SDL_Surface *graphics::LoadPicture(const std::string &file)
{
	int w, h, n;
	stbi_uc *pixels = stbi_load(file.c_str(), &w, &h, &n, 4);
	if (!pixels) {
		fprintf(stderr, "Couldn't load file \"%s\": %s\n", file.c_str(), stbi_failure_reason());
		exit (1);
	}

	SDL_Surface *picture = SDL_CreateRGBSurfaceWithFormatFrom(pixels, w, h, 32, 4*w, SDL_PIXELFORMAT_RGBA32);
	if (!picture) {
		fprintf(stderr, "Out of memory!\n");
		exit(1);
	}
	return picture;
}

void graphics::FreePicture(SDL_Surface *picture) {
	stbi_image_free(picture->pixels);
	SDL_FreeSurface(picture);
}

void graphics::DrawTextured(float x1, float y1, float x2, float y2, float x3, float y3,
float tx1, float ty1, float tx2, float ty2, float tx3, float ty3) {

	glTexCoord2f(tx1, ty1);
	glVertex2f(x1, y1);

	glTexCoord2f(tx2, ty2);
	glVertex2f(x2, y2);

	glTexCoord2f(tx3, ty3);
	glVertex2f(x3, y3);
}

void graphics::DrawSolid(float x1, float y1, float x2, float y2, float x3, float y3) {
	glVertex2f(x1, y1);
	glVertex2f(x2, y2);
	glVertex2f(x3, y3);
}

void graphics::OutlineTriangle(float x1, float y1, float x2, float y2, float x3, float y3) {
	glVertex2f(x1, y1);
	glVertex2f(x2, y2);
	glVertex2f(x2, y2);
	glVertex2f(x3, y3);
	glVertex2f(x3, y3);
	glVertex2f(x1, y1);
}


float graphics::projectx(double x) {
	return Window.width*((x-Window.centerx)/Window.showx + 0.5);
}

float graphics::projecty(double y) {
	return Window.height*((Window.centery-y)/Window.showy + 0.5);
}

double graphics::backprojectx(float x) {
	return (x/Window.width - 0.5)*Window.showx + Window.centerx;
}

double graphics::backprojecty(float y) {
	return (0.5 - y/Window.height)*Window.showy + Window.centery;
}

GLuint graphics::texture(const std::string &filename) {
	if (headless) return 0;

	std::map<std::string, GLuint>::iterator it = textures.find(filename);
	if (it != textures.end()) return it->second;

	SDL_Surface *s = LoadPicture(filename);

	GLuint texID;
	glGenTextures(1, &texID);
	glBindTexture(GL_TEXTURE_2D, texID);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, s->w, s->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);

	FreePicture(s);

	textures[filename] = texID;
	return texID;
}

void graphics::clear(float r, float g, float b) {
	glClearColor(r, g, b, 1.0);
	glClear(GL_COLOR_BUFFER_BIT);

	glEnable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);

	glLoadIdentity();

	glTranslatef(0, Window.height, 0);
	glScalef(1, -1, 1);
}
