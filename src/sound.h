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

#ifndef _SOUND_H_
#define _SOUND_H_

#include <string>

// A small mixer. Volumes go from 0 to 128. Nothing here does anything, or
// fails, unless Start() has succeeded.

namespace sound {
	struct chunk;

	bool Start();
	void Stop();

	chunk *LoadWAV(const std::string &filename); // 0 if it fails
	void FreeChunk(chunk *c);

	void ChunkVolume(chunk *c, int volume);
	void ChannelVolume(int channel, int volume); // -1: all channels
	void HaltChannel(int channel);

	void PlayChunk(int channel, chunk *c, int loops); // -1: any free channel, endless

	// Fades out what is playing, then fades in the new track and repeats it.
	void PlayMusic(const std::string &filename);
	void MusicVolume(int volume);
	void FadeOutMusic(int ms);

	void Suspend(bool on); // while the game can't be seen
};

#endif
