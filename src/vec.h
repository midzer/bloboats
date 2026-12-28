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

#ifndef _VEC_H_
#define _VEC_H_

#include <math.h>

// Replays only store keys, so the order of the calculations here must not change.

class vec {
public:
	vec():x(0),y(0) {}
	vec(double x, double y):x(x),y(y) {}

	double abscross(const vec &b) const { return fabs(x*b.y-y*b.x); }
	double cross(const vec &b) const { return x*b.y-y*b.x; }
	double dot(const vec &b) const { return x*b.x+y*b.y; }
	double abs() const { return sqrt(x*x+y*y); }
	double abs2() const { return x*x+y*y; }

	void rotate(double cosx, double sinx) {
		double nx = x*cosx - y*sinx;
		y = x*sinx + y*cosx;
		x = nx;
	}

	vec operator+(const vec &b) const { return vec(x+b.x, y+b.y); }
	vec operator-(const vec &b) const { return vec(x-b.x, y-b.y); }
	vec operator*(double b) const { return vec(x*b, y*b); }
	// dividing by zero leaves the vector as it is
	vec operator/(double b) const { return b==0 ? *this : vec(x/b, y/b); }

	vec &operator+=(const vec &b) { x+=b.x; y+=b.y; return *this; }
	vec &operator-=(const vec &b) { x-=b.x; y-=b.y; return *this; }
	vec &operator*=(double b) { x*=b; y*=b; return *this; }
	vec &operator/=(double b) { if (b!=0) { x/=b; y/=b; } return *this; }

	double x, y;
};

#endif
