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

#include "level.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <vector>

#include "graphics.h"
#include "window.h"
#include "config.h"
#include "water.h"
#include "path.h"

extern path *Path;

extern graphics Graphics;
extern window Window;
extern config Config;
extern water Water;

level::level(const char *filename, double cx, double cy, double angle, double scale, const char *tex) :
	w(0), numwalls(0)
{
	texID = Graphics.texture( Path->data(tex) );
	if (!loadlevel(filename, cx, cy, angle, scale)) {
		fprintf (stderr, "Error in loading file \"%s\"! Critical!\n", filename);
		exit(1);
	}
}

level::~level() {
	delete[] w;
}

bool level::loadlevel(const char *filename, double cx, double cy, double angle, double scale) {
	// loads the level (surprise!)

	FILE *fp = fopen( Path->data(filename).c_str(), "r");
	if (!fp) return false;

	// read number of vertices and number of edges, at most 10000 of each
	int numvertices;
	if ( fscanf(fp, "%d %d\n", &numvertices, &numwalls) != 2 ||
		numvertices < 0 || numvertices >= 10000 || numwalls < 0 || numwalls >= 10000)
	{
		fclose(fp);
		return false;
	}

	std::vector<vec> verts(numvertices);
	w = new wall[numwalls];

	double cosx = cos(angle);
	double sinx = sin(angle);

	bool ok = true;

	for (int i=0; ok && i<numvertices; i++) {
		float x, y;
		if (fscanf(fp, "%f %f\n", &x, &y) != 2) {
			ok = false;
			break;
		}

		verts[i] = vec(x, y);
		verts[i].rotate(cosx, sinx);
		verts[i] += vec(cx, cy);
		verts[i] *= scale;
	}

	for (int i=0; ok && i<numwalls; i++) {
		int a, b, c;
		if (fscanf(fp, "%d %d %d\n", &a, &b, &c) == 3 &&
			a>=0 && b>=0 && c>=0 && a<numvertices && b<numvertices && c<numvertices)
		{
			w[i] = wall( verts[a], verts[b], verts[c] );
		} else ok = false;
	}

	fclose(fp);
	return ok;
}

void level::displaywater() {
	if (Config.decoration == DEC_UGLY) {
		glDisable(GL_BLEND);
		glColor3f(0.0, 0.0, 1.0);
		glBegin(GL_LINES);
		for (int i=0; i<20; i++) {
			for (int j=0; j<2; j++) {
				float x = (i+j)*Window.width/20.0;
				glVertex2f(x, Graphics.projecty( Water.w(Graphics.backprojectx(x)) ));
			}
		}
		glEnd();
		glColor3f(1.0, 1.0, 1.0);
		return;
	}

	if (Config.decoration == DEC_LOW) {
		glDisable(GL_BLEND);
		glColor3f(0.4, 0.4, 1.0);
	} else {
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
		glColor4f(0.4, 0.4, 1.0, 0.8);
	}

	// The waves are more than 100 m long, so straight pieces of 8 pixels will do.
	const int step = 8;
	float bottom = Window.height;
	float x1 = 0;
	float y1 = fmin(bottom, Graphics.projecty( Water.w(Graphics.backprojectx(x1)) ));

	glBegin(GL_QUADS);
	while (x1 < Window.width) {
		float x2 = x1+step;
		float y2 = fmin(bottom, Graphics.projecty( Water.w(Graphics.backprojectx(x2)) ));
		if (y1 < bottom || y2 < bottom) {
			glVertex2f(x1, y1);
			glVertex2f(x2, y2);
			glVertex2f(x2, bottom);
			glVertex2f(x1, bottom);
		}
		x1 = x2;
		y1 = y2;
	}
	glEnd();
}

void level::display() {

	glDisable(GL_TEXTURE_2D);

	displaywater();

	if (Config.decoration == DEC_LOW) {
		glColor3f(0.85,0.68,0.26);
		glBegin(GL_TRIANGLES);
		for (int i=0; i<numwalls; i++) w[i].displayground_solid();
		glEnd();
	} else if (Config.decoration == DEC_FULL) {
		glColor4f(1.0,1.0,1.0,1.0);
		glDisable(GL_BLEND);
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, texID);
		glBegin(GL_TRIANGLES);
		for (int i=0; i<numwalls; i++) w[i].displayground();
		glEnd();
	}
	glColor3f(1.0,1.0,1.0);

	if (Config.decoration != DEC_UGLY) glEnable(GL_TEXTURE_2D);
	for (int i=0; i < numwalls; i++) {
		w[i].displayedges();
	}

	glEnable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);
}
