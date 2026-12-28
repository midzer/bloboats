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

#include "sound.h"

#include <stdio.h>
#include <string.h>
#include <vector>

#include "SDL.h"

#define STB_VORBIS_HEADER_ONLY
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_STDIO
#include "../third_party/stb_vorbis.c"

#ifdef __EMSCRIPTEN__
#include "web.h"
#endif

static const int RATE = 44100;
static const int CHANNELS = 16;
static const int FADE = 500; // ms

struct sound::chunk {
	std::vector<Sint16> samples; // stereo
	int volume = 128;
};

struct channel {
	sound::chunk *playing = 0;
	size_t pos = 0;
	int loops = 0;
	int volume = 128;
};

struct track {
	std::vector<unsigned char> file;
	stb_vorbis *vorbis = 0;
	~track() { if (vorbis) stb_vorbis_close(vorbis); }
};

static SDL_AudioDeviceID device = 0;

// All below is shared with the audio thread: use a lock.
static channel channels[CHANNELS];
static track *current = 0, *next = 0, *done = 0;
static int musicvolume = 128;
static float fade = 0; // 0 to 1
static float fadestep = 0; // per sample

class lock {
public:
	lock() { if (device) SDL_LockAudioDevice(device); }
	~lock() { if (device) SDL_UnlockAudioDevice(device); }
};

static void mixmusic(int *out, int frames) {
	static Sint16 buf[2048];

	while (frames > 0) {
		if (fadestep < 0 && fade <= 0) {
			// Memory is freed outside the audio thread.
			if (current && !done) {
				done = current;
				current = 0;
			}
			fadestep = 0;
		}
		if (!current) {
			if (!next) return;
			current = next;
			next = 0;
			fade = 0;
			fadestep = 1000.0f/FADE/RATE;
		}

		int want = frames < 1024 ? frames : 1024;
		int got = stb_vorbis_get_samples_short_interleaved(current->vorbis, 2, buf, want*2);
		if (got <= 0) {
			stb_vorbis_seek_start(current->vorbis);
			got = stb_vorbis_get_samples_short_interleaved(current->vorbis, 2, buf, want*2);
			if (got <= 0) return;
		}

		for (int i=0; i<got; i++) {
			int volume = (int)(fade*musicvolume*2); // 8 bits
			out[2*i] += buf[2*i]*volume >> 8;
			out[2*i+1] += buf[2*i+1]*volume >> 8;
			fade += fadestep;
			if (fade > 1) fade = 1;
			if (fade < 0) fade = 0;
		}
		out += 2*got;
		frames -= got;
	}
}

static void mixchannel(channel &ch, int *out, int count) {
	while (ch.playing && count > 0) {
		const std::vector<Sint16> &samples = ch.playing->samples;
		int volume = ch.volume*ch.playing->volume; // 14 bits
		int left = (int)(samples.size()-ch.pos);
		int n = left < count ? left : count;

		const Sint16 *in = samples.data()+ch.pos;
		if (volume) for (int i=0; i<n; i++) out[i] += in[i]*volume >> 14;

		out += n;
		count -= n;
		ch.pos += n;
		if (ch.pos >= samples.size()) {
			ch.pos = 0;
			if (ch.loops == 0) ch.playing = 0;
			else if (ch.loops > 0) ch.loops--;
		}
	}
}

static void SDLCALL callback(void *, Uint8 *stream, int len) {
	static int mix[2*1024];
	Sint16 *out = (Sint16*)stream;
	int frames = len/4;

	while (frames > 0) {
		int n = frames < 1024 ? frames : 1024;
		memset(mix, 0, n*2*sizeof(int));

		mixmusic(mix, n);
		for (channel &ch : channels) mixchannel(ch, mix, 2*n);

		for (int i=0; i<2*n; i++) {
			int s = mix[i];
			out[i] = s > 32767 ? 32767 : s < -32768 ? -32768 : s;
		}
		out += 2*n;
		frames -= n;
	}
}

bool sound::Start() {
	if (device) return true;

	if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
		fprintf (stderr, "No sound: %s\n", SDL_GetError());
		return false;
	}

	SDL_AudioSpec want;
	SDL_zero(want);
	want.freq = RATE;
	want.format = AUDIO_S16SYS;
	want.channels = 2;
	want.samples = 2048;
	want.callback = callback;

	device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
	if (!device) {
		fprintf (stderr, "No sound: %s\n", SDL_GetError());
		return false;
	}
	SDL_PauseAudioDevice(device, 0);
	return true;
}

void sound::Stop() {
	if (!device) return;
	SDL_CloseAudioDevice(device);
	device = 0;
	for (channel &ch : channels) ch.playing = 0;
	delete current;
	delete next;
	delete done;
	current = next = done = 0;
}

sound::chunk *sound::LoadWAV(const std::string &filename) {
	if (!device) return 0;

	SDL_AudioSpec spec;
	Uint8 *data;
	Uint32 len;
	if (!SDL_LoadWAV(filename.c_str(), &spec, &data, &len)) {
		fprintf (stderr, "Couldn't load \"%s\": %s\n", filename.c_str(), SDL_GetError());
		return 0;
	}

	chunk *c = 0;
	SDL_AudioCVT cvt;
	if (SDL_BuildAudioCVT(&cvt, spec.format, spec.channels, spec.freq, AUDIO_S16SYS, 2, RATE) >= 0) {
		std::vector<Uint8> buf((size_t)len*cvt.len_mult);
		memcpy(buf.data(), data, len);
		cvt.buf = buf.data();
		cvt.len = cvt.len_cvt = len;
		if (!cvt.needed || SDL_ConvertAudio(&cvt) == 0) {
			c = new chunk;
			c->samples.resize(cvt.len_cvt/4*2);
			memcpy(c->samples.data(), buf.data(), c->samples.size()*2);
		}
	}
	SDL_FreeWAV(data);

	if (c && c->samples.empty()) {
		delete c;
		c = 0;
	}
	if (!c) fprintf (stderr, "Couldn't use \"%s\"\n", filename.c_str());
	return c;
}

void sound::FreeChunk(chunk *c) {
	{
		lock l;
		for (channel &ch : channels) if (ch.playing == c) ch.playing = 0;
	}
	delete c;
}

void sound::ChunkVolume(chunk *c, int volume) {
	if (!c) return;
	lock l;
	c->volume = SDL_min(volume, 128);
}

void sound::ChannelVolume(int channel, int volume) {
	lock l;
	for (int i=0; i<CHANNELS; i++) {
		if (i == channel || channel == -1) channels[i].volume = SDL_min(volume, 128);
	}
}

void sound::HaltChannel(int channel) {
	lock l;
	channels[channel].playing = 0;
}

void sound::PlayChunk(int channel, chunk *c, int loops) {
	if (!c) return;
	lock l;
	for (int i=0; i<CHANNELS && channel == -1; i++) {
		if (!channels[i].playing) channel = i;
	}
	if (channel == -1) return;
	channels[channel].playing = c;
	channels[channel].pos = 0;
	channels[channel].loops = loops;
}

static int request = 0; // number of the last track asked for

static void musicloaded(int number, std::vector<unsigned char> &&file) {
	if (!device || number != request) return;

	track *t = new track;
	t->file = std::move(file);
	int error = 0;
	t->vorbis = stb_vorbis_open_memory(t->file.data(), (int)t->file.size(), &error, NULL);
	if (!t->vorbis) {
		fprintf (stderr, "Couldn't play the music (error %d)\n", error);
		delete t;
		return;
	}

	track *old1, *old2;
	{
		lock l;
		old1 = next;
		old2 = done;
		done = 0;
		next = t;
	}
	delete old1;
	delete old2;
}

void sound::PlayMusic(const std::string &filename) {
	if (!device) return;
	request++;
	FadeOutMusic(FADE);

#ifdef __EMSCRIPTEN__
	web_fetch(filename.c_str(), request, musicloaded);
#else
	std::vector<unsigned char> file;
	if (FILE *fp = fopen(filename.c_str(), "rb")) {
		unsigned char buf[16384];
		size_t n;
		while ( (n = fread(buf, 1, sizeof(buf), fp)) > 0) file.insert(file.end(), buf, buf+n);
		fclose(fp);
	}
	musicloaded(request, std::move(file));
#endif
}

void sound::MusicVolume(int volume) {
	lock l;
	musicvolume = volume;
}

void sound::FadeOutMusic(int ms) {
	lock l;
	if (current) fadestep = -1000.0f/ms/RATE;
}

void sound::Suspend(bool on) {
	if (device) SDL_PauseAudioDevice(device, on);
}
