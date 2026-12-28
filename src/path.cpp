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

#include "path.h"

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>

#include "SDL.h"

#ifdef __EMSCRIPTEN__
#include "web.h"
#endif

static bool makedir(const std::string &dir) {
#ifdef _WIN32
	return mkdir(dir.c_str()) == 0 || errno == EEXIST;
#else
	return mkdir(dir.c_str(), 0775) == 0 || errno == EEXIST;
#endif
}

path::path() {
	std::string base;
	if (char *s = SDL_GetBasePath()) {
		base = s;
		SDL_free(s);
	}

	const std::string places[] = {
		base+"data", base+"../data", "data",
#ifdef BLOBOATS_DATADIR
		BLOBOATS_DATADIR,
#endif
	};
	for (const std::string &place : places) {
		datadir = place;
		if (exists(data("fonts/font.png"))) break;
	}

#ifdef __EMSCRIPTEN__
	privdir = "/bloboats";
#else
	const char *home = getenv("HOME");
	if (home && *home) privdir = std::string(home)+"/.bloboats";
	else if (char *s = SDL_GetPrefPath("", "bloboats")) {
		privdir = s;
		SDL_free(s);
	} else privdir = "private";
#endif
}

void path::prepare() {
	if (!makedir(privdir) || !makedir(priv("ghost")) || !makedir(priv("records"))) {
		fprintf (stderr, "Couldn't create directory \"%s\": %s\n", privdir.c_str(), strerror(errno));
		exit(1);
	}
#ifdef __EMSCRIPTEN__
	web_restore(privdir.c_str());
#endif
}

void path::saved(const std::string &s) const {
#ifdef __EMSCRIPTEN__
	web_keep(s.c_str(), priv(s).c_str());
#else
	(void)s;
#endif
}

void path::remove(const std::string &s) const {
	::remove(priv(s).c_str());
#ifdef __EMSCRIPTEN__
	web_forget(s.c_str());
#endif
}

bool path::exists(const std::string &file) const {
	FILE *fp = fopen(file.c_str(), "rb");
	if (fp) fclose(fp);
	return fp != 0;
}

bool path::copyfile(const std::string &from, const std::string &to) const {
	FILE *infile = fopen(from.c_str(), "rb");
	if (!infile) {
		fprintf (stderr, "Couldn't open \"%s\" for reading!\n", from.c_str());
		return false;
	}
	FILE *outfile = fopen(to.c_str(), "wb");
	if (!outfile) {
		fprintf (stderr, "Couldn't open \"%s\" for writing!\n", to.c_str());
		fclose(infile);
		return false;
	}

	char buf[4096];
	size_t n;
	while ( (n = fread(buf, 1, sizeof(buf), infile)) > 0) fwrite(buf, 1, n, outfile);

	bool ok = !ferror(infile) && !ferror(outfile);
	fclose(infile);
	return fclose(outfile) == 0 && ok;
}
