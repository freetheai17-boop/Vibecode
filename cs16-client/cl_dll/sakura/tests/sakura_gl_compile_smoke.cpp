// Compile smoke for sakura_gl.h (desktop + simulated GLES).
// Desktop:  g++ -std=c++17 -I../source -c sakura_gl_compile_smoke.cpp -o /tmp/gl_smoke.o
// GLES:     g++ -std=c++17 -DSAKURA_GLES -I../source -c sakura_gl_compile_smoke.cpp -o /tmp/gl_smoke_gles.o
#include "compat/sakura_gl.h"

int sakura_gl_smoke_symbols(void)
{
	GLenum mode = GL_TRIANGLES;
	(void)mode;
#ifdef GL_QUADS
	mode = GL_QUADS;
#endif
#ifdef GL_FOG
	mode = GL_FOG;
#endif
#ifdef GL_CLAMP
	mode = GL_CLAMP;
#endif
#if defined(SAKURA_GLES) || defined(ANDROID) || defined(__ANDROID__)
	glBegin(GL_LINES);
	glVertex3f(0.f, 0.f, 0.f);
	glEnd();
	glOrtho(0.0, 1.0, 1.0, 0.0, -1.0, 1.0);
	glPushAttrib(0);
	glPopAttrib();
#endif
	(void)mode;
	return 0;
}
