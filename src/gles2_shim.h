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

#ifndef _GLES2_SHIM_H_
#define _GLES2_SHIM_H_

// The part of OpenGL 2.1 that Bloboats uses, on top of OpenGL ES 2.0 or WebGL 1.
// Everything goes through one shader. Neighbouring draws that share texture and
// blending are sent as one.
//
// Only 2D: matrices can move and scale, but not rotate. Textures are multiplied
// with the colour, as with GL_MODULATE.

#include "SDL_opengles2.h"

#define GL_QUADS 0x0007
#define GL_PROJECTION 0x1701
#define GL_MODELVIEW 0x1700

bool gles2_init(); // once there is a context
void gles2_flush(); // before swapping buffers

void gles2_begin(GLenum mode);
void gles2_end();
void gles2_vertex(float x, float y);
void gles2_texcoord(float u, float v);
void gles2_color(float r, float g, float b, float a);
void gles2_enable(GLenum what, bool on);
void gles2_bindtexture(GLenum target, GLuint tex);
void gles2_blendfunc(GLenum src, GLenum dst);
void gles2_clear(GLbitfield mask);
void gles2_viewport(int x, int y, int w, int h);
void gles2_matrixmode(GLenum mode);
void gles2_loadidentity();
void gles2_translate(float x, float y);
void gles2_scale(float x, float y);

#ifndef GLES2_SHIM_ITSELF
#define glBegin gles2_begin
#define glEnd gles2_end
#define glVertex2f gles2_vertex
#define glTexCoord2f gles2_texcoord
#define glColor3f(r, g, b) gles2_color(r, g, b, 1.0f)
#define glColor4f gles2_color
#define glEnable(what) gles2_enable(what, true)
#define glDisable(what) gles2_enable(what, false)
#define glBindTexture gles2_bindtexture
#define glBlendFunc gles2_blendfunc
#define glClear gles2_clear
#define glViewport gles2_viewport
#define glMatrixMode gles2_matrixmode
#define glLoadIdentity gles2_loadidentity
#define glTranslatef(x, y, z) gles2_translate(x, y)
#define glScalef(x, y, z) gles2_scale(x, y)
#define glOrtho(l, r, b, t, n, f) \
	(gles2_scale(2.0f/((r)-(l)), 2.0f/((t)-(b))), \
	 gles2_translate(-((r)+(l))/2.0f, -((t)+(b))/2.0f))
#endif

#endif
