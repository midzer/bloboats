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

#include "particle.h"

#include <stdio.h>
#include <stdlib.h>

particle::particle():mass(0),g(0),bfactor(0) {
	alive=false;
	onwall=0;
	sticky=false;
	immobile=false;
	damage=0;
	inwater=false;
	cheatmode=false;

}
particle::particle(vec p, vec v, double mass, double g, double bfactor):p(p),v(v),mass(mass),g(g),bfactor(bfactor) {
	alive=true;
	onwall=0;
	sticky=false;
	immobile=false;
	damage=0;
	inwater=false;
	cheatmode=false;
}

void particle::set(vec p, vec v) {
	this->p=p;
	this->v=v;
}

void particle::act(double dt, wall **walls, int numwalls) {
	// if we're close enough to a wall, set onwall even if we're not going towards the wall
	if (!alive) return;

	onwall = 0;

	// check if we're gonna hit a wall

	int nearestwall = detectcollision (dt, p, v, walls, numwalls);

	if ( nearestwall < 0 ) {
		/* no collision */
		// delta_location = delta_time * speed
		if (!immobile) {
			p+=v*dt;
			onwall=false;
		}
		else v=vec(0,0);

	} else {
		// collided to wall nearestwall.
		wall *w = walls[nearestwall];

		// Is the wall special?
		if ( (w->type_ab != WALL_DEFAULT && w->type_ab != WALL_GROUND) ||
				(w->type_ac != WALL_DEFAULT && w->type_ac != WALL_GROUND) ||
				(w->type_bc != WALL_DEFAULT && w->type_bc != WALL_GROUND) )
			{
			// Uh-oh. Need to know which side it collided.

			vec AP = p - w->oa;
			vec BP = p - w->oa-w->ab;

			double VxAB = v.cross(w->ab);
			double VxAC = v.cross(w->ac);
			double VxBC = v.cross(w->bc);

			double ABxAP = w->ab.cross(AP);
			double ACxAP = w->ac.cross(AP);
			double BCxBP = w->bc.cross(BP);


			// calculate the closest edge of the face

			double tAB=t_to_edge(AP, v, w->ab, ABxAP, VxAB);
			double tAC=t_to_edge(AP, v, w->ac, ACxAP, VxAC);
			double tBC=t_to_edge(BP, v, w->bc, BCxBP, VxBC);

			vec nAB;
			int ntype=0;

			if (tAB <= tAC && tAB <= tBC) {
				ntype = w->type_ab;
				nAB = w->ab;
			} else if (tAC <= tAB && tAC <= tBC) {
				ntype = w->type_ac;
				nAB = w->ac;
			} else if (tBC <= tAB && tBC <= tAC) {
				ntype = w->type_bc;
				nAB = w->bc;
			} else {
				fprintf (stderr, "particle.cpp::act: fault in axioms of reals.\n");
				return;
			}

			// ok, now we know the edge. Now we must collide with the wall.

			vec oldv = v;

			switch (ntype) {
				case WALL_DEFAULT:
				case WALL_GROUND:
					if (!onwall) damage += v.abs();
					v=vec(0,0);
					onwall=true;
				break;
				case WALL_ICE:
					v = nAB*(v.dot(nAB)/nAB.abs2());
					if (!onwall) {				
						damage += (oldv-v).abs();
					}
					if (detectcollision (dt, p, v, walls, numwalls) < 0) p+=v*dt;
					onwall=true;
				break;

				default:
					fprintf (stderr, "particle::act: erroneous ntype\n");
					exit(1);
				break;
			}

		} else {
			// All normal wall. Mark damage.
			if (!onwall) damage += v.abs();
			v=vec(0,0);
			onwall=true;
		}

	}

	// gravitation: delta_v =  delta_t * g;
	v += vec(0,g)*dt;

}

int particle::detectcollision (double dt, vec &p, vec &v, wall **walls, int numwalls) {
	for (int i=0; i<numwalls; i++) {
		if (detectcollision(dt, p, v, walls[i]) ) return i;
	}
	return -1;
}

int particle::detectcollision (double dt, vec &p, vec &v, wall *w) {
	vec ap = p - w->oa + v*dt;

	double n = ap.cross(w->ac)*w->ab_x_ac_inv;
	if (n<0) return 0;

	double m = w->ab.cross(ap)*w->ab_x_ac_inv;
	if (m<0 || n+m>1) return 0;

	// Oh no! We're hitting!
	return true;
}

int particle::detectcollision_nov (vec &p, wall *w) {
	vec ap = p - w->oa;

	double n = ap.cross(w->ac)*w->ab_x_ac_inv;
	if (n<0) return 0;

	double m = w->ab.cross(ap)*w->ab_x_ac_inv;
	if (m<0 || n+m>1) return 0;

	// Oh no! We're hitting!
	return true;
}

bool particle::is_onwall(vec &centerab, vec &ab, vec &ab_hat, double lenp2 ) {
	vec PT = p-centerab;
	double h = PT.abscross(ab_hat);

	// 0 <= AP dot AB / AB <= AB  <=>  0 <= AP dot AB one <= AB len

	double x = fabs(PT.dot( ab_hat ) );
	if (x > lenp2) return false;

	if (h < WALL_ONWALL_DIST) return true;
	return false;
}

double particle::t_to_edge(vec AP, vec V, vec AB, double ABxAP, double VxAB) {
	if (VxAB != 0.0) {
		double VxAP = v.cross(AP);
		double tAB = ABxAP / VxAB;
		if (tAB <= 0.0) return 1000;
		double kAB = VxAP / VxAB;
		if (kAB < 0.0 || kAB > 1.0) return 1000.0;
		return tAB;
	}
	return 1000.0;
}
