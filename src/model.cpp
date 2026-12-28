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

#include "model.h"
#include "config.h"

#include "path.h"

extern path *Path;

extern graphics Graphics;
extern config Config;

const float gravity = -9.81*1.5;

model::model(double hardness): hardness(hardness), hardness_p(hardness) {
}

model::model() {
}

model::~model() {
	delete[] t;
	delete[] p;
	delete[] s;
}


bool model::loadmodel(const char *filename, double cx, double cy, double angle, double scale, double hardness, double damp) {
	// loads the model (surprise!)

	FILE *fp = fopen( Path->data(filename).c_str(), "r");

	if (!fp) {
		fprintf(stderr, "No such file: \"%s\"\n", filename);
		return false;
	}

	if ( fscanf(fp, "%d %d\n", &numparticles, &numsprings) != 2 ||
		numparticles <= 0 || numsprings < 0) {
		fprintf(stderr, "Corrupted file! Number of particles or springs.\n");
		fclose(fp);
		return false;
	}
	p = new particle[numparticles];
	s = new spring[numsprings];

	double cosx = cos(angle);
	double sinx = sin(angle);

	for (int i=0; i<numparticles; i++) {
		p[i] = particle( vec(0,0), vec(0,0), 1.0 /* kg */, gravity, 0.05);

		float x, y;

		if (fscanf(fp, "%f %f\n", &x, &y)!=2) {
			fprintf (stderr, "Corrupted file! (x, y)\n");
			fclose(fp);
		return false;
		}

		p[i].p.x = x;
		p[i].p.y = y;
		p[i].p.rotate(cosx, sinx);
		p[i].p*=scale;
		p[i].p += vec(cx, cy);
	}

	for (int i=0; i<numsprings; i++) {
		int a, b;
		if (fscanf(fp, "%d %d\n", &a, &b)!=2) {
			fprintf (stderr, "Corrupted file!\n");
			fclose(fp);
		return false;
		}
		if (a>=0 && b>=0 && a<numparticles && b<numparticles) {
			vec d = p[a].p - p[b].p;
			s[i] = spring( &p[a], &p[b], d.abs(), 0.0, hardness, damp);
		} else {
			fprintf(stderr, "Corrupted file!\n");
			fclose(fp);
		return false;
		}
	}

	fclose(fp);

	return true;
}

void model::springs_act(double dt) {
	for (int i = 0; i < numsprings; i++) {
		s[i].act(dt);
	}
}

bool model::flip(wall *walls, int numwalls) {
	vec mp = midpoint();
	vec akseli = p[28].p-p[15].p; // whoops.. only for paatti-model.. Who cares ;)
	akseli = vec(-akseli.y, akseli.x);
	akseli = akseli/akseli.abs();


	bool inwall=false;

	for (int i=0; i<numparticles; i++) {
		vec n = mp-p[i].p;
		vec p2 = p[i].p + akseli*(akseli.dot(n)*2);

		for (int j=0; (j<numwalls && !inwall); j++) {
			inwall = p[i].detectcollision_nov(p2, &walls[j]);
		}

		if (inwall) {
			return false;
		}
	}

	for (int i=0; i<numparticles; i++) {
		vec n = mp-p[i].p;
		p[i].p += akseli*(akseli.dot(n)*2);

	}
	return true;
}

void model::particles_act(double dt, wall *walls, int numwalls, double t) {
// copy meaningful walls to another array and check only them.

	nearby.clear();

	vec mid = midpoint();
	for (int i=0; i<numwalls; i++) {
		float r = walls[i].r+radius;
		if ( radius <= 0 || (walls[i].mp - mid).abs2() <= r*r+1.0 ) nearby.push_back(&walls[i]);
	}

	// particles act
	for (int j=0; j<numparticles; j++) {
		p[j].act(dt, nearby.data(), (int)nearby.size());
	}
}

void model::display() {
	if (!t) return;

	if (Config.decoration != DEC_UGLY) {
		glBindTexture(GL_TEXTURE_2D, texID);
		glBegin(GL_TRIANGLES);
		for (int i=0; i<numtriangles; i++) t[i].display();
		glEnd();
	} else {
		glColor3f( ugly_r, ugly_g, ugly_b );
		glDisable(GL_TEXTURE_2D);
		glBegin(GL_LINES);
		for (int i=0; i<numtriangles; i++) t[i].display_lines();
		glEnd();
		glEnable(GL_TEXTURE_2D);
		glColor3f( 1.0, 1.0, 1.0 );
	}
}

vec model::midpoint() {
	vec avg(p[0].p);

	int num=1;

	for (int i=1; i<numparticles; i++) {
		if (p[i].alive) {
			avg += p[i].p;
			num++;
		}
	}

	avg/=num;

	return avg;
}

vec model::midv() {
	vec avg(p[0].v);

	int num=1;

	for (int i=1; i<numparticles; i++) {
		if (p[i].alive) {
			avg += p[i].v;
			num++;
		}
	}

	avg/=num;

	return avg;
}

void model::momentum(double M, double dt) { // kgm^2/s^2
	// apply momentum.  M = F*r = m*a*r [kg*m/s^2*m] => M*dt/(m*r) = dv. M = 1.0 kgm^2/s^2
	vec avg = midpoint();
	for (int i=0; i<numparticles; i++) {
		vec d = p[i].p - avg;
		vec dv(-d.y, d.x);
		dv *= M*( dt/ (d.abs()*p[i].mass) );//  M kgm^2/s^2 * s / m / kg -> m/s
		p[i].v += dv;
	}
}


void model::bendleft(double dt) {
}
void model::bendright(double dt) {
}

void model::stretchup(double dt) {
}
void model::stretchdown(double dt) {
}

void model::strive(double dt) {
}
void model::duck(double dt) {
}

void model::update(double dt) {
}


void model::stick(bool onoff) {
}

bool model::checkgoal(vec goalr, float r) {
	for (int i=0; i<numparticles; i++) {
		if ((p[i].p-goalr).abs2() < r*r) return true;
	}
	return false;
}

void model::settime(double t) {
	time=t;
}

float model::getdamage() {
	return 0.0;
}

float model::getwaterdamage() {
	return 0.0;
}

void model::updatewalls() {
}

bool model::checkwalls(vec mp) {
	return false;
}
