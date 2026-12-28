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

/* Plays a run from tests/runs and compares every 100th step with hashes made by
   the original game::simulate() of Bloboats 1.0.2: of the positions and speeds
   of all particles. Then checks that the recording of the run, saved and loaded,
   replays to the same end, and that racing against it changes nothing. */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include "../src/config.h"
#include "../src/font.h"
#include "../src/game.h"
#include "../src/graphics.h"
#include "../src/media.h"
#include "../src/path.h"
#include "../src/water.h"
#include "../src/window.h"

graphics Graphics;
window Window;
config Config;
path *Path;
media Media;
water Water;
font Font, Font_bl;

#ifdef __EMSCRIPTEN__
#include "../src/keyboard.h"
keyboard Keyboard; // for web.cpp
void savesettings() {}
#endif

typedef unsigned long long hash;

static void add(hash &h, const model *m) {
	if (!m) return;
	for (int i=0; i<m->numparticles; i++) {
		const double q[4] = {m->p[i].p.x, m->p[i].p.y, m->p[i].v.x, m->p[i].v.y};
		unsigned char b[sizeof(q)];
		memcpy(b, q, sizeof(q));
		for (size_t k=0; k<sizeof(b); k++) {
			h ^= b[k];
			h *= 1099511628211ull;
		}
	}
}

static hash hashof(const game &g) {
	hash h = 14695981039346656037ull;
	add(h, g.malli);
	add(h, g.ghostboat);
	add(h, g.goal);
	for (size_t i=0; i<g.enemies.size(); i++) add(h, g.enemies[i]);
	add(h, g.mallidead);
	add(h, g.ghostdead);
	return h;
}

struct outcome {
	double time; // -1 if failed
	int steps;
	hash boat;
};

static outcome play(int level, const std::vector<Uint8> *input, recording *ghost,
	const std::vector<hash> *expected, recording *record)
{
	game g;
	g.load(level, input != 0, ghost);

	game::result result = game::RUNNING;
	int step = 0;
	while (result == game::RUNNING && step < 6000) {
		if (expected && step%100 == 0 && (size_t)step/100 < expected->size() && hashof(g) != (*expected)[step/100]) {
			printf("differs from the original before step %d (%f s)\n", step, g.t);
			exit(1);
		}
		result = g.step(input && (size_t)step < input->size() ? (*input)[step] : 0);
		step++;
	}
	if (record) *record = g.record;

	outcome o;
	o.time = result == game::FINISHED ? g.t : -1;
	o.steps = step;
	o.boat = 14695981039346656037ull;
	add(o.boat, g.followed());
	return o;
}

static void check(const char *what, const outcome &a, const outcome &b) {
	if (a.time == b.time && a.boat == b.boat) return;
	printf("%s: %.17g s instead of %.17g s%s\n", what, a.time, b.time, a.boat == b.boat ? "" : ", elsewhere");
	exit(1);
}

int main(int argc, char **argv) {
	if (argc != 3) return 2;

	path p;
	Path = &p;
	p.datadir = argv[1];
	Graphics.headless = true;

	FILE *fp = fopen(argv[2], "r");
	int level, steps;
	char time[64];
	if (!fp || fscanf(fp, "level %d time %63s steps %d input", &level, time, &steps) != 3) return 2;

	std::vector<Uint8> input;
	int keys, times;
	while (fscanf(fp, "%d*%d", &keys, &times) == 2) input.insert(input.end(), times, keys);

	// Then lines of step and hash. The first step has just been taken for keys.
	std::vector<hash> expected;
	hash h;
	do {
		if (keys != (int)expected.size()*100 || fscanf(fp, "%llx", &h) != 1) return 2;
		expected.push_back(h);
	} while (fscanf(fp, "%d", &keys) == 1);
	fclose(fp);
	if (expected.size() < 10 || input.empty()) return 2;

	recording record, loaded;
	outcome run = play(level, &input, 0, &expected, &record);
	double original = strtod(time, NULL);
	if (run.time != original || (original > 0 && run.steps != steps)) {
		printf("ends after %.17g s, %d steps instead of %.17g s, %d steps\n", run.time, run.steps, original, steps);
		return 1;
	}

	char file[64];
	sprintf(file, "test_physics_%d.brc", level);
	record.name = "TESTER";
	bool ok = record.save(file) && loaded.load(file) && loaded.name == "TESTER" && (int)loaded.level == level;
	remove(file);
	if (!ok) {
		printf("The recording can't be saved and loaded\n");
		return 1;
	}

	check("replay", play(level, 0, &loaded, 0, 0), run);
	check("race against the ghost", play(level, &input, &loaded, 0, 0), run);

	printf("%d steps, %d hashes, time %f\n", run.steps, (int)expected.size(), run.time);
	return 0;
}
