#pragma once

// Cross-platform GL entry for Sakura (desktop GL, GL4ES via engine, NanoGL/GLES1).
#if defined(SAKURA_GLES) || defined(ANDROID) || defined(__ANDROID__)
	// CRITICAL: do not link/call libGLESv1_CM while Xash uses GL4ES.
	// All entry points come from sakura_gles_dispatch (engine GetProcAddress).
	#include "sakura_gles_dispatch.h"

	#ifndef GL_QUADS
	#define GL_QUADS 0x0007
	#endif
	#ifndef GL_POLYGON
	#define GL_POLYGON 0x0009
	#endif
	#ifndef GL_TRIANGLES
	#define GL_TRIANGLES 0x0004
	#endif
	#ifndef GL_LINES
	#define GL_LINES 0x0001
	#endif
	#ifndef GL_POINTS
	#define GL_POINTS 0x0000
	#endif
	#ifndef GL_POLYGON_MODE
	#define GL_POLYGON_MODE 0x0B40
	#endif
	#ifndef GL_FILL
	#define GL_FILL 0x1B02
	#endif
	#ifndef GL_LINE
	#define GL_LINE 0x1B01
	#endif
	#ifndef GL_POINT
	#define GL_POINT 0x1B00
	#endif
	#ifndef GL_FOG
	#define GL_FOG 0x0B60
	#endif
	#ifndef GL_FOG_MODE
	#define GL_FOG_MODE 0x0B65
	#endif
	#ifndef GL_FOG_DENSITY
	#define GL_FOG_DENSITY 0x0B62
	#endif
	#ifndef GL_FOG_START
	#define GL_FOG_START 0x0B63
	#endif
	#ifndef GL_FOG_END
	#define GL_FOG_END 0x0B64
	#endif
	#ifndef GL_FOG_COLOR
	#define GL_FOG_COLOR 0x0B66
	#endif
	#ifndef GL_LINEAR
	#define GL_LINEAR 0x2601
	#endif
	#ifndef GL_NEAREST
	#define GL_NEAREST 0x2600
	#endif
	#ifndef GL_EXP
	#define GL_EXP 0x0800
	#endif
	#ifndef GL_LINE_SMOOTH
	#define GL_LINE_SMOOTH 0x0B20
	#endif
	#ifndef GL_TEXTURE_2D
	#define GL_TEXTURE_2D 0x0DE1
	#endif
	#ifndef GL_GREATER
	#define GL_GREATER 0x0204
	#endif
	#ifndef GL_LESS
	#define GL_LESS 0x0201
	#endif
	#ifndef GL_DEPTH_TEST
	#define GL_DEPTH_TEST 0x0B71
	#endif
	#ifndef GL_BLEND
	#define GL_BLEND 0x0BE2
	#endif
	#ifndef GL_SRC_ALPHA
	#define GL_SRC_ALPHA 0x0302
	#endif
	#ifndef GL_ONE_MINUS_SRC_ALPHA
	#define GL_ONE_MINUS_SRC_ALPHA 0x0303
	#endif
	#ifndef GL_CULL_FACE
	#define GL_CULL_FACE 0x0B44
	#endif
	#ifndef GL_STENCIL_TEST
	#define GL_STENCIL_TEST 0x0B90
	#endif
	#ifndef GL_SCISSOR_TEST
	#define GL_SCISSOR_TEST 0x0C11
	#endif
	#ifndef GL_FRONT_AND_BACK
	#define GL_FRONT_AND_BACK 0x0408
	#endif
	#ifndef GL_FRONT
	#define GL_FRONT 0x0404
	#endif
	#ifndef GL_BACK
	#define GL_BACK 0x0405
	#endif
	#ifndef GL_CLAMP
	#define GL_CLAMP 0x2900
	#endif
	#ifndef GL_CLAMP_TO_EDGE
	#define GL_CLAMP_TO_EDGE 0x812F
	#endif
	#ifndef GL_TEXTURE_WRAP_S
	#define GL_TEXTURE_WRAP_S 0x2802
	#endif
	#ifndef GL_TEXTURE_WRAP_T
	#define GL_TEXTURE_WRAP_T 0x2803
	#endif
	#ifndef GL_TEXTURE_MIN_FILTER
	#define GL_TEXTURE_MIN_FILTER 0x2801
	#endif
	#ifndef GL_TEXTURE_MAG_FILTER
	#define GL_TEXTURE_MAG_FILTER 0x2800
	#endif
	#ifndef GL_TEXTURE_BINDING_2D
	#define GL_TEXTURE_BINDING_2D 0x8069
	#endif
	#ifndef GL_VIEWPORT
	#define GL_VIEWPORT 0x0BA2
	#endif
	#ifndef GL_SCISSOR_BOX
	#define GL_SCISSOR_BOX 0x0C10
	#endif
	#ifndef GL_ENABLE_BIT
	#define GL_ENABLE_BIT 0x00002000
	#endif
	#ifndef GL_TRANSFORM_BIT
	#define GL_TRANSFORM_BIT 0x00001000
	#endif
	#ifndef GL_UNSIGNED_BYTE
	#define GL_UNSIGNED_BYTE 0x1401
	#endif
	#ifndef GL_UNSIGNED_SHORT
	#define GL_UNSIGNED_SHORT 0x1403
	#endif
	#ifndef GL_UNSIGNED_INT
	#define GL_UNSIGNED_INT 0x1405
	#endif
	#ifndef GL_FLOAT
	#define GL_FLOAT 0x1406
	#endif
	#ifndef GL_RGBA
	#define GL_RGBA 0x1908
	#endif
	#ifndef GL_UNPACK_ROW_LENGTH
	#define GL_UNPACK_ROW_LENGTH 0x0CF2
	#endif
	#ifndef GL_UNPACK_ALIGNMENT
	#define GL_UNPACK_ALIGNMENT 0x0CF5
	#endif
	#ifndef GL_SHADE_MODEL
	#define GL_SHADE_MODEL 0x0B54
	#endif
	#ifndef GL_SMOOTH
	#define GL_SMOOTH 0x1D01
	#endif
	#ifndef GL_FLAT
	#define GL_FLAT 0x1D00
	#endif
	#ifndef GL_LIGHTING
	#define GL_LIGHTING 0x0B50
	#endif
	#ifndef GL_COLOR_MATERIAL
	#define GL_COLOR_MATERIAL 0x0B57
	#endif
	#ifndef GL_TEXTURE_ENV
	#define GL_TEXTURE_ENV 0x2300
	#endif
	#ifndef GL_TEXTURE_ENV_MODE
	#define GL_TEXTURE_ENV_MODE 0x2200
	#endif
	#ifndef GL_MODULATE
	#define GL_MODULATE 0x2100
	#endif
	#ifndef GL_ALPHA_TEST
	#define GL_ALPHA_TEST 0x0BC0
	#endif
	#ifndef GL_VERTEX_ARRAY
	#define GL_VERTEX_ARRAY 0x8074
	#endif
	#ifndef GL_COLOR_ARRAY
	#define GL_COLOR_ARRAY 0x8076
	#endif
	#ifndef GL_TEXTURE_COORD_ARRAY
	#define GL_TEXTURE_COORD_ARRAY 0x8078
	#endif
	#ifndef GL_NORMAL_ARRAY
	#define GL_NORMAL_ARRAY 0x8075
	#endif
	#ifndef GL_PROJECTION
	#define GL_PROJECTION 0x1701
	#endif
	#ifndef GL_MODELVIEW
	#define GL_MODELVIEW 0x1700
	#endif
	#ifndef GL_TEXTURE
	#define GL_TEXTURE 0x1702
	#endif
	#ifndef GL_MATRIX_MODE
	#define GL_MATRIX_MODE 0x0BA0
	#endif
	#ifndef GL_PROJECTION_MATRIX
	#define GL_PROJECTION_MATRIX 0x0BA7
	#endif
	#ifndef GL_MODELVIEW_MATRIX
	#define GL_MODELVIEW_MATRIX 0x0BA6
	#endif
	#ifndef GL_BLEND_SRC
	#define GL_BLEND_SRC 0x80C8
	#endif
	#ifndef GL_BLEND_DST
	#define GL_BLEND_DST 0x80C9
	#endif
	#ifndef GL_DEPTH_WRITEMASK
	#define GL_DEPTH_WRITEMASK 0x0B72
	#endif
	#ifndef GL_COLOR_WRITEMASK
	#define GL_COLOR_WRITEMASK 0x0C23
	#endif
	#ifndef GL_TEXTURE0
	#define GL_TEXTURE0 0x84C0
	#endif
	#ifndef GL_ARRAY_BUFFER
	#define GL_ARRAY_BUFFER 0x8892
	#endif
	#ifndef GL_ELEMENT_ARRAY_BUFFER
	#define GL_ELEMENT_ARRAY_BUFFER 0x8893
	#endif
	#ifndef GL_MAX_TEXTURE_SIZE
	#define GL_MAX_TEXTURE_SIZE 0x0D33
	#endif
	#ifndef GL_LUMINANCE
	#define GL_LUMINANCE 0x1909
	#endif
	#ifndef GL_LUMINANCE_ALPHA
	#define GL_LUMINANCE_ALPHA 0x190A
	#endif
	#ifndef GL_RGB
	#define GL_RGB 0x1907
	#endif
	#ifndef GL_LINEAR_MIPMAP_LINEAR
	#define GL_LINEAR_MIPMAP_LINEAR 0x2703
	#endif
	#ifndef GL_REPEAT
	#define GL_REPEAT 0x2901
	#endif
	#ifndef GL_EXTENSIONS
	#define GL_EXTENSIONS 0x1F03
	#endif
	#ifndef GL_TEXTURE_WIDTH
	#define GL_TEXTURE_WIDTH 0x1000
	#endif
	#ifndef GL_TEXTURE_HEIGHT
	#define GL_TEXTURE_HEIGHT 0x1001
	#endif
	#ifndef GL_PACK_ALIGNMENT
	#define GL_PACK_ALIGNMENT 0x0D05
	#endif
	#ifndef GL_BGR
	#define GL_BGR 0x80E0
	#endif
	#ifndef GL_BGRA
	#define GL_BGRA 0x80E1
	#endif
	#ifndef GL_GENERATE_MIPMAP
	#define GL_GENERATE_MIPMAP 0x8191
	#endif
	#ifndef GL_COMPRESSED_RGB
	#define GL_COMPRESSED_RGB 0x84ED
	#endif
	#ifndef GL_COMPRESSED_RGBA
	#define GL_COMPRESSED_RGBA 0x84EE
	#endif
	#ifndef GL_TEXTURE_CUBE_MAP
	#define GL_TEXTURE_CUBE_MAP 0x8513
	#endif
	#ifndef GL_TEXTURE_CUBE_MAP_POSITIVE_X
	#define GL_TEXTURE_CUBE_MAP_POSITIVE_X 0x8515
	#endif
	#ifndef GL_TEXTURE_CUBE_MAP_NEGATIVE_X
	#define GL_TEXTURE_CUBE_MAP_NEGATIVE_X 0x8516
	#endif
	#ifndef GL_TEXTURE_CUBE_MAP_POSITIVE_Y
	#define GL_TEXTURE_CUBE_MAP_POSITIVE_Y 0x8517
	#endif
	#ifndef GL_TEXTURE_CUBE_MAP_NEGATIVE_Y
	#define GL_TEXTURE_CUBE_MAP_NEGATIVE_Y 0x8518
	#endif
	#ifndef GL_TEXTURE_CUBE_MAP_POSITIVE_Z
	#define GL_TEXTURE_CUBE_MAP_POSITIVE_Z 0x8519
	#endif
	#ifndef GL_TEXTURE_CUBE_MAP_NEGATIVE_Z
	#define GL_TEXTURE_CUBE_MAP_NEGATIVE_Z 0x851A
	#endif
	#ifndef GL_MAX_CUBE_MAP_TEXTURE_SIZE
	#define GL_MAX_CUBE_MAP_TEXTURE_SIZE 0x851C
	#endif
	#ifndef GL_TEXTURE_BINDING_CUBE_MAP
	#define GL_TEXTURE_BINDING_CUBE_MAP 0x8514
	#endif
	#ifndef GL_CLAMP_TO_BORDER
	#define GL_CLAMP_TO_BORDER 0x812D
	#endif
	#ifndef GL_MIRRORED_REPEAT
	#define GL_MIRRORED_REPEAT 0x8370
	#endif

	// Soft stubs for immediate-mode APIs missing on GLES / unused on Android UI path.
	#ifndef glPolygonMode
	static inline void sakura_glPolygonMode(unsigned, unsigned) {}
	#define glPolygonMode sakura_glPolygonMode
	#endif
	#ifndef glBegin
	static inline void sakura_glBegin(unsigned) {}
	#define glBegin sakura_glBegin
	#endif
	#ifndef glEnd
	static inline void sakura_glEnd(void) {}
	#define glEnd sakura_glEnd
	#endif
	#ifndef glVertex3fv
	static inline void sakura_glVertex3fv(const float*) {}
	#define glVertex3fv sakura_glVertex3fv
	#endif
	#ifndef glVertex3f
	static inline void sakura_glVertex3f(float, float, float) {}
	#define glVertex3f sakura_glVertex3f
	#endif
	#ifndef glVertex2f
	static inline void sakura_glVertex2f(float, float) {}
	#define glVertex2f sakura_glVertex2f
	#endif
	#ifndef glNormal3fv
	static inline void sakura_glNormal3fv(const float*) {}
	#define glNormal3fv sakura_glNormal3fv
	#endif
	#ifndef glTexCoord2f
	static inline void sakura_glTexCoord2f(float, float) {}
	#define glTexCoord2f sakura_glTexCoord2f
	#endif
	#ifndef glPushAttrib
	static inline void sakura_glPushAttrib(unsigned) {}
	#define glPushAttrib sakura_glPushAttrib
	#endif
	#ifndef glPopAttrib
	static inline void sakura_glPopAttrib(void) {}
	#define glPopAttrib sakura_glPopAttrib
	#endif

#elif defined(_WIN32)
	#ifndef WIN32_LEAN_AND_MEAN
	#define WIN32_LEAN_AND_MEAN
	#endif
	#ifndef NOMINMAX
	#define NOMINMAX
	#endif
	#ifdef HSPRITE
	#undef HSPRITE
	#endif
	#define HSPRITE SAKURA_GL_WINDOWS_HSPRITE
	#include <windows.h>
	#undef HSPRITE
	#ifdef min
	#undef min
	#endif
	#ifdef max
	#undef max
	#endif
	#include <GL/gl.h>
#else
	#include <GL/gl.h>
#endif
