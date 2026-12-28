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

#include "recording.h"

void recording::add(Uint8 controls) {
	if (!runs.empty() && (runs.back()>>10) == controls && (runs.back()&0x03FF) != 0x03FF) runs.back()++;
	else runs.push_back(controls<<10);
}

bool recording::get(Uint8 *controls) {
	if (pos >= runs.size()) {
		*controls = 0;
		return false;
	}
	*controls = runs[pos]>>10;
	if (used++ == (runs[pos]&0x03FF)) {
		used = 0;
		pos++;
	}
	return true;
}

void recording::rewind() {
	pos = 0;
	used = 0;
}

static void put(FILE *fp, Uint32 n, int bytes) {
	for (; bytes>0; bytes--, n>>=8) fputc(n&0xFF, fp);
}

static bool take(FILE *fp, Uint32 *n, int bytes) {
	*n = 0;
	for (int i=0; i<bytes; i++) {
		int c = fgetc(fp);
		if (c == EOF) return false;
		*n |= (Uint32)c<<(8*i);
	}
	return true;
}

bool recording::save(const char *path) const {
	FILE *fp = fopen(path, "wb");
	if (!fp) return false;
	put(fp, RECORDVERSION, 4);
	put(fp, level, 4);
	fwrite(name.c_str(), 1, name.size()+1, fp);
	for (size_t i=0; i<runs.size(); i++) put(fp, runs[i], 2);
	bool ok = !ferror(fp);
	return fclose(fp) == 0 && ok;
}

bool recording::load(const char *path) {
	FILE *fp = fopen(path, "rb");
	if (!fp) return false;

	runs.clear();
	name.clear();
	rewind();

	Uint32 version, n;
	bool ok = take(fp, &version, 4) && version == RECORDVERSION && take(fp, &level, 4);
	while (ok) {
		int c = fgetc(fp);
		if (c == '\0') break;
		if (c == EOF || name.size() >= 200) ok = false;
		else name += (char)c;
	}
	while (ok && take(fp, &n, 2)) runs.push_back(n);

	fclose(fp);
	return ok;
}
