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

#include "web.h"

#include <emscripten.h>
#include <stdio.h>
#include <string.h>

#include "SDL.h"

#include "config.h"
#include "keyboard.h"
#include "screen.h"
#include "sound.h"

// Names that the page uses are in quotes, as the closure compiler renames others.

EM_JS_DEPS(bloboats, "$FS,$UTF8ToString,$stringToUTF8");

// ---------------------------------------------------------------------------
// Saved games

EM_JS(void, js_restore, (const char *dir), {
	const prefix = "bloboats/";
	try {
		for (let i = 0; i < window.localStorage.length; i++) {
			const name = window.localStorage.key(i);
			if (!name.startsWith(prefix)) continue;
			try {
				const bytes = Uint8Array.from(atob(window.localStorage.getItem(name)), (c) => c.charCodeAt(0));
				FS.writeFile(UTF8ToString(dir) + "/" + name.slice(prefix.length), bytes);
			} catch (e) {
				console.warn("Can't restore " + name, e);
			}
		}
	} catch (e) {
		console.warn("No localStorage: nothing will be saved.", e);
	}
})

EM_JS(void, js_keep, (const char *name, const char *file), {
	try {
		let text = "";
		for (const byte of FS.readFile(UTF8ToString(file))) text += String.fromCharCode(byte);
		window.localStorage.setItem("bloboats/" + UTF8ToString(name), btoa(text));
	} catch (e) {
		console.warn("Can't save " + UTF8ToString(name), e);
	}
})

EM_JS(void, js_forget, (const char *name), {
	try {
		window.localStorage.removeItem("bloboats/" + UTF8ToString(name));
	} catch (e) {
	}
})

void web_restore(const char *dir) {
	js_restore(dir);
}

void web_keep(const char *name, const char *file) {
	js_keep(name, file);
}

void web_forget(const char *name) {
	js_forget(name);
}

// ---------------------------------------------------------------------------
// Downloads

typedef void (*fetched)(int, std::vector<unsigned char>&&);

EM_JS(void, js_fetch, (const char *url, int number, void *done), {
	fetch(UTF8ToString(url)).then((r) => {
		if (!r.ok) throw r.status;
		return r.arrayBuffer();
	}).then((buffer) => {
		const p = _malloc(buffer.byteLength);
		HEAPU8.set(new Uint8Array(buffer), p);
		_web_fetched(number, done, p, buffer.byteLength);
		_free(p);
	}).catch((e) => {
		console.warn("Can't download the music", e);
		_web_fetched(number, done, 0, 0);
	});
})

extern "C" EMSCRIPTEN_KEEPALIVE void web_fetched(int number, fetched done, const unsigned char *data, int size) {
	done(number, std::vector<unsigned char>(data, data+size));
}

void web_fetch(const char *url, int number, fetched done) {
	js_fetch(url, number, (void*)done);
}

// ---------------------------------------------------------------------------
// Touch screens

extern keyboard Keyboard;
extern config Config;

// The keys of the page: first those of a race as in Config.keys, then these.
extern "C" EMSCRIPTEN_KEEPALIVE void web_key(int number, int down) {
	static const SDL_Keycode menukeys[] = {
		SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN, SDLK_ESCAPE, SDLK_DELETE
	};
	const int menus = sizeof(menukeys)/sizeof(*menukeys);
	if (number < 0 || number >= KEYS+menus) return;
	Keyboard.Event(number < KEYS ? Config.keys[number] : menukeys[number-KEYS], down);
}

EM_JS(void, js_touchkeys, (const char *mode), {
	Module["touchMode"]?.(UTF8ToString(mode));
})

void web_touchkeys(const char *mode) {
	static const char *last = "";
	if (strcmp(mode, last) == 0) return;
	last = mode; // they are all literals
	js_touchkeys(mode);
}

EM_JS(void, js_asktext, (const char *title, int maxlen), {
	Module["answer"] = null;
	Module["askText"]?.(UTF8ToString(title), maxlen);
})

EM_JS(int, js_gettext, (char *text, int size), {
	const answer = Module["answer"];
	if (!answer) return 0;
	Module["answer"] = null;
	stringToUTF8(answer["text"], text, size);
	return answer["ok"] ? 1 : -1;
})

void web_asktext(const char *title, int maxlen) {
	js_asktext(title, maxlen);
}

int web_gettext(std::string *text) {
	char s[256] = "";
	int done = js_gettext(s, sizeof(s));
	*text = s;
	return done;
}

// ---------------------------------------------------------------------------
// The page

// Not every browser allows it here, outside of an event. Then the finger that
// has chosen it does it on leaving the screen, or the next one.
EM_JS(void, js_fullscreen, (), {
	if (document.fullscreenElement) {
		document.exitFullscreen();
		return;
	}
	const root = document.documentElement;
	const request = () => root.requestFullscreen?.({"navigationUI": "hide"});
	Promise.resolve(request()).catch(() => {
		addEventListener("pointerup", () => { request()?.catch(() => {}); }, {"once": true});
	});
})

void web_togglefullscreen() {
	js_fullscreen();
}

extern "C" EMSCRIPTEN_KEEPALIVE void web_visible(int visible) {
	sound::Suspend(!visible);
	if (!visible) savesettings(); // this may be the last chance
}

EM_JS(void, js_start, (), {
	document.addEventListener("visibilitychange", () => _web_visible(document.hidden ? 0 : 1));
	addEventListener("pagehide", () => _web_visible(0));
	addEventListener("pageshow", () => _web_visible(1));

	// SDL only tries at the start of a touch, which is too early for browsers.
	const resume = () => {
		const audio = Module["SDL2"]?.audioContext;
		if (audio && audio.state != "running") audio.resume();
	};
	addEventListener("pointerup", resume);
	addEventListener("keydown", resume);

	window.dispatchEvent(new Event("resize")); // SDL takes over the size of the canvas
})

void web_start() {
	js_start();
}
