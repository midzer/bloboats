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

#ifdef BLOBOATS_GLES2

#define GLES2_SHIM_ITSELF
#include "gles2_shim.h"

#include <initializer_list>
#include <stddef.h>
#include <stdio.h>

struct vertex {
	float x, y, u, v;
	GLubyte color[4];
};

// position = scale*p + move
struct matrix {
	float sx, sy, mx, my;
};

// What a draw call depends on.
struct drawstate {
	GLenum mode;
	GLuint tex;
	bool blend;
	GLenum src, dst;

	bool operator!=(const drawstate &b) const {
		return mode != b.mode || tex != b.tex || blend != b.blend ||
			(blend && (src != b.src || dst != b.dst));
	}
};

static const int CAPACITY = 6*1024;

static vertex vertices[CAPACITY];
static int count = 0;
static drawstate batch; // of vertices[]
static drawstate wanted; // as the game has set it
static bool textured = true;
static GLuint bound = 0; // texture the game has bound
static GLuint white = 0; // stands in when not textured
static vertex now; // colour and texture coordinates for the next vertex

static GLenum beginmode;
static int corner; // number of vertices since glBegin
static vertex quad[4];

static matrix matrices[2] = {{1,1,0,0}, {1,1,0,0}}; // modelview, projection
static int whichmatrix = 0;

static GLuint compile(GLenum type, const char *source) {
	GLuint shader = glCreateShader(type);
	glShaderSource(shader, 1, &source, NULL);
	glCompileShader(shader);
	GLint ok = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char log[1024] = "";
		glGetShaderInfoLog(shader, sizeof(log), NULL, log);
		fprintf (stderr, "Couldn't compile shader: %s\n", log);
	}
	return shader;
}

bool gles2_init() {
	GLuint program = glCreateProgram();
	glAttachShader(program, compile(GL_VERTEX_SHADER,
		"attribute vec2 position;\n"
		"attribute vec2 texcoord;\n"
		"attribute vec4 color;\n"
		"varying vec2 uv;\n"
		"varying lowp vec4 tint;\n"
		"void main() {\n"
		"	gl_Position = vec4(position, 0.0, 1.0);\n"
		"	uv = texcoord;\n"
		"	tint = color;\n"
		"}\n"));
	// The ground repeats its texture many times, which mediump can't resolve.
	glAttachShader(program, compile(GL_FRAGMENT_SHADER,
		"#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
		"precision highp float;\n"
		"#else\n"
		"precision mediump float;\n"
		"#endif\n"
		"uniform sampler2D tex;\n"
		"varying vec2 uv;\n"
		"varying lowp vec4 tint;\n"
		"void main() {\n"
		"	gl_FragColor = texture2D(tex, uv)*tint;\n"
		"}\n"));
	glBindAttribLocation(program, 0, "position");
	glBindAttribLocation(program, 1, "texcoord");
	glBindAttribLocation(program, 2, "color");
	glLinkProgram(program);
	GLint ok = 0;
	glGetProgramiv(program, GL_LINK_STATUS, &ok);
	if (!ok) {
		fprintf (stderr, "Couldn't link the shaders\n");
		return false;
	}
	glUseProgram(program);
	glUniform1i(glGetUniformLocation(program, "tex"), 0);

	GLuint buffer;
	glGenBuffers(1, &buffer);
	glBindBuffer(GL_ARRAY_BUFFER, buffer);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(vertex), (void*)offsetof(vertex, x));
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(vertex), (void*)offsetof(vertex, u));
	glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(vertex), (void*)offsetof(vertex, color));
	for (int i=0; i<3; i++) glEnableVertexAttribArray(i);

	const GLubyte pixel[4] = {255, 255, 255, 255};
	glGenTextures(1, &white);
	glBindTexture(GL_TEXTURE_2D, white);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel);

	wanted.src = GL_ONE;
	wanted.dst = GL_ZERO;
	gles2_color(1, 1, 1, 1);
	return true;
}

void gles2_flush() {
	if (!count) return;

	glBindTexture(GL_TEXTURE_2D, batch.tex);
	if (batch.blend) {
		glEnable(GL_BLEND);
		glBlendFunc(batch.src, batch.dst);
	} else glDisable(GL_BLEND);

	glBufferData(GL_ARRAY_BUFFER, count*sizeof(vertex), vertices, GL_STREAM_DRAW);
	glDrawArrays(batch.mode, 0, count);
	count = 0;

	glBindTexture(GL_TEXTURE_2D, bound); // glTexImage2D and the like rely on it
}

void gles2_begin(GLenum mode) {
	beginmode = mode;
	corner = 0;

	wanted.mode = mode == GL_QUADS ? GL_TRIANGLES : mode;
	wanted.tex = textured ? bound : white;
	if (count && batch != wanted) gles2_flush();
	batch = wanted;
}

void gles2_end() {
}

void gles2_vertex(float x, float y) {
	const matrix &m = matrices[0], &p = matrices[1];
	now.x = p.sx*(m.sx*x + m.mx) + p.mx;
	now.y = p.sy*(m.sy*y + m.my) + p.my;

	// Only between whole lines and triangles, as CAPACITY is a multiple of both.
	if (count == CAPACITY) gles2_flush();

	if (beginmode == GL_QUADS) {
		quad[corner++] = now;
		if (corner == 4) {
			corner = 0;
			for (int i : {0, 1, 2, 0, 2, 3}) vertices[count++] = quad[i];
		}
	} else vertices[count++] = now;
}

void gles2_texcoord(float u, float v) {
	now.u = u;
	now.v = v;
}

static GLubyte tobyte(float f) {
	return f <= 0 ? 0 : f >= 1 ? 255 : (GLubyte)(f*255 + 0.5f);
}

void gles2_color(float r, float g, float b, float a) {
	now.color[0] = tobyte(r);
	now.color[1] = tobyte(g);
	now.color[2] = tobyte(b);
	now.color[3] = tobyte(a);
}

void gles2_enable(GLenum what, bool on) {
	if (what == GL_TEXTURE_2D) textured = on;
	else if (what == GL_BLEND) wanted.blend = on;
}

void gles2_bindtexture(GLenum target, GLuint tex) {
	bound = tex;
	glBindTexture(target, tex); // the game may be about to fill it
}

void gles2_blendfunc(GLenum src, GLenum dst) {
	wanted.src = src;
	wanted.dst = dst;
}

void gles2_clear(GLbitfield mask) {
	gles2_flush();
	glClear(mask);
}

void gles2_viewport(int x, int y, int w, int h) {
	gles2_flush();
	glViewport(x, y, w, h);
}

void gles2_matrixmode(GLenum mode) {
	whichmatrix = mode == GL_PROJECTION;
}

void gles2_loadidentity() {
	matrices[whichmatrix] = {1, 1, 0, 0};
}

void gles2_translate(float x, float y) {
	matrix &m = matrices[whichmatrix];
	m.mx += m.sx*x;
	m.my += m.sy*y;
}

void gles2_scale(float x, float y) {
	matrix &m = matrices[whichmatrix];
	m.sx *= x;
	m.sy *= y;
}

#endif
