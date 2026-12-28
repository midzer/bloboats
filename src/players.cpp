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

#include "players.h"

#include <stdio.h>
#include <stdlib.h>

#include "config.h"
#include "path.h"

extern config Config;
extern path *Path;

std::string timestring(double time) {
	time += 0.001; // rounding ;-)
	char s[64];
	snprintf (s, sizeof(s), "%d:%.2d.%.2d", (int)(time/60), (int)time%60, (int)(time*100.0)%100);
	return s;
}

player *players::current() {
	int i = Config.currentplayer;
	return i >= 0 && i < MAXPLAYERS && Player[i].inuse ? &Player[i] : 0;
}

bool players::played(int level) const {
	const player *p = const_cast<players*>(this)->current();
	return cheatmode || (p && p->times[level][0] >= 0.005);
}

int players::lock(int level) const {
	if (played(level)) return 0;
	int missing = 0;
	for (int i=0; i<=level; i++) if (!played(i)) missing++;
	return missing <= 3 ? 1 : 2;
}

void players::setname(int num, const std::string &name) {
	Player[num] = player();
	Player[num].name = name;
	Player[num].inuse = true;
}

void players::erase(int num) {
	Player[num] = player();
	if (Config.currentplayer == num) Config.currentplayer = -1;
}

int players::addtime(int level, double time) {
	int message = MSG_TIME;

	player *p = current();
	if (!p) return message;

	double *own = p->times[level];
	for (int i=0; i<TIMES; i++) {
		if (time < own[i] || own[i] < 0.009) {
			for (int j=TIMES-1; j>i; j--) own[j] = own[j-1];
			own[i] = time;
			break;
		}
	}

	levelinfo &lev = levels[level];
	for (int i=0; i<TIMES; i++) {
		if (time < lev.times[i]) {
			for (int j=TIMES-1; j>i; j--) {
				lev.times[j] = lev.times[j-1];
				lev.nicks[j] = lev.nicks[j-1];
			}
			lev.times[i] = time;
			lev.nicks[i] = p->name;

			if (i==0) Config.newtimes |= (1<<level);
			message = i==0 ? MSG_RECORD : MSG_TOPTEN;
			break;
		}
	}
	return message;
}

// Reads a line, without its end. False at the end of the file.
static bool getline(FILE *fp, std::string *line) {
	line->clear();
	int c;
	while ( (c = fgetc(fp)) != EOF && c != '\n') if (c != '\r') *line += (char)c;
	return c != EOF || !line->empty();
}

void players::load() {
	loadlevels();

	FILE *fp = fopen( Path->priv("players.dat").c_str(), "r");
	if (fp) {
		std::string line;
		for (int i=0; i<MAXPLAYERS && getline(fp, &line); i++) {
			player p;
			p.name = line.substr(0, NICK_MAXLEN);
			p.inuse = !p.name.empty();

			if (getline(fp, &line)) p.tuxfound = (Uint32)strtoul(line.c_str(), 0, 10);

			for (int lev=0; lev<MAXLEVELS; lev++) {
				for (int num=0; num<TIMES; num++) {
					if (getline(fp, &line)) p.times[lev][num] = strtod(line.c_str(), 0);
				}
			}
			if (p.inuse) Player[i] = p;
		}
		fclose(fp);
	}
	if (!current()) Config.currentplayer = -1;
}

void players::loadlevels() {
	std::string file = Path->priv("levels.dat");
	if (!Path->exists(file)) Path->copyfile(Path->data("defaults/private/levels.dat"), file);

	FILE *fp = fopen(file.c_str(), "r");
	char line[200], word[200];

	levels.clear();
	while (fp && levels.size() < MAXLEVELS && fgets(line, sizeof(line), fp) && sscanf(line, "%199s", word) == 1) {
		levelinfo lev;
		lev.name = word;

		for (int j=0; j<TIMES; j++) {
			if (!fgets(line, sizeof(line), fp) || sscanf(line, "%199s %f", word, &lev.times[j]) != 2) {
				fprintf (stderr, "Error in \"%s\". Critical!\n", file.c_str());
				exit(1);
			}
			lev.nicks[j] = word;
		}

		lev.rank[0] = lev.rank[1] = 0.0;
		std::string hsc = Path->data("levels/meri"+std::to_string(levels.size())+".hsc");
		FILE *rank = fopen(hsc.c_str(), "r");
		if (!rank || fscanf(rank, "%f %f", &lev.rank[0], &lev.rank[1]) != 2) {
			fprintf (stderr, "Couldn't get rank times from file \"%s\"\n", hsc.c_str());
		}
		if (rank) fclose(rank);

		levels.push_back(lev);
	}
	if (fp) fclose(fp);

	if (levels.empty()) {
		fprintf (stderr, "No levels in \"%s\". Critical!\n", file.c_str());
		exit(1);
	}
}

void players::savelevels() {
	FILE *fp = fopen( Path->priv("levels.dat").c_str(), "w");
	if (!fp) {
		fprintf (stderr, "Couldn't save \"%s\"\n", Path->priv("levels.dat").c_str());
		return;
	}
	for (size_t i=0; i<levels.size(); i++) {
		fprintf (fp, "%s\n", levels[i].name.c_str());
		for (int j=0; j<TIMES; j++) {
			fprintf (fp, "%s %f\n", levels[i].nicks[j].c_str(), levels[i].times[j]);
		}
	}
	fclose(fp);
	Path->saved("levels.dat");
}

void players::save() {
	savelevels();

	FILE *fp = fopen( Path->priv("players.dat").c_str(), "w");
	if (!fp) {
		fprintf (stderr, "Couldn't save \"%s\"\n", Path->priv("players.dat").c_str());
		return;
	}
	for (int i=0; i<MAXPLAYERS; i++) {
		fprintf (fp, "%s\n%u\n", Player[i].name.c_str(), (unsigned)Player[i].tuxfound);
		for (int u=0; u<MAXLEVELS; u++) {
			for (int v=0; v<TIMES; v++) fprintf (fp, "%f\n", Player[i].times[u][v]);
		}
	}
	fclose(fp);
	Path->saved("players.dat");
}
