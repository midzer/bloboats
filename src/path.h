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

#ifndef _PATH_H_
#define _PATH_H_

#include <string>

class path {
public:
	path(); // finds the data

	void prepare(); // creates the directory for saved files; exits if it can't

	std::string data(const std::string &s) const { return datadir+"/"+s; }
	std::string priv(const std::string &s) const { return privdir+"/"+s; }

	// To be called after writing or deleting a file in privdir. The browser
	// version also keeps those files in the browser's local storage.
	void saved(const std::string &s) const;
	void remove(const std::string &s) const;

	bool exists(const std::string &file) const;
	bool copyfile(const std::string &from, const std::string &to) const;

	std::string datadir;
	std::string privdir;
};

#endif
