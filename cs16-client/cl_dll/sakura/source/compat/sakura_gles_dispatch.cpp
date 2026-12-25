#include "sakura_gles_dispatch.h"

#if defined(ANDROID) || defined(__ANDROID__) || defined(SAKURA_GLES)

#include <dlfcn.h>

void (*sakura_glEnable)(GLenum) = nullptr;
void (*sakura_glDisable)(GLenum) = nullptr;
GLboolean (*sakura_glIsEnabled)(GLenum) = nullptr;
void (*sakura_glGetIntegerv)(GLenum, GLint*) = nullptr;
void (*sakura_glGetFloatv)(GLenum, GLfloat*) = nullptr;
void (*sakura_glGetBooleanv)(GLenum, GLboolean*) = nullptr;
void (*sakura_glGetTexEnviv)(GLenum, GLenum, GLint*) = nullptr;
void (*sakura_glViewport)(GLint, GLint, GLsizei, GLsizei) = nullptr;
void (*sakura_glScissor)(GLint, GLint, GLsizei, GLsizei) = nullptr;
void (*sakura_glClear)(GLbitfield) = nullptr;
void (*sakura_glClearColor)(GLclampf, GLclampf, GLclampf, GLclampf) = nullptr;
void (*sakura_glBlendFunc)(GLenum, GLenum) = nullptr;
void (*sakura_glDepthFunc)(GLenum) = nullptr;
void (*sakura_glDepthMask)(GLboolean) = nullptr;
void (*sakura_glColorMask)(GLboolean, GLboolean, GLboolean, GLboolean) = nullptr;
void (*sakura_glCullFace)(GLenum) = nullptr;
void (*sakura_glFrontFace)(GLenum) = nullptr;
void (*sakura_glAlphaFunc)(GLenum, GLclampf) = nullptr;
void (*sakura_glShadeModel)(GLenum) = nullptr;
void (*sakura_glMatrixMode)(GLenum) = nullptr;
void (*sakura_glLoadIdentity)(void) = nullptr;
void (*sakura_glLoadMatrixf)(const GLfloat*) = nullptr;
void (*sakura_glPushMatrix)(void) = nullptr;
void (*sakura_glPopMatrix)(void) = nullptr;
void (*sakura_glOrthof)(GLfloat, GLfloat, GLfloat, GLfloat, GLfloat, GLfloat) = nullptr;
void (*sakura_glColor4f)(GLfloat, GLfloat, GLfloat, GLfloat) = nullptr;
void (*sakura_glColor4ub)(GLubyte, GLubyte, GLubyte, GLubyte) = nullptr;
void (*sakura_glLineWidth)(GLfloat) = nullptr;
void (*sakura_glPointSize)(GLfloat) = nullptr;
void (*sakura_glBindTexture)(GLenum, GLuint) = nullptr;
void (*sakura_glGenTextures)(GLsizei, GLuint*) = nullptr;
void (*sakura_glDeleteTextures)(GLsizei, const GLuint*) = nullptr;
void (*sakura_glTexParameteri)(GLenum, GLenum, GLint) = nullptr;
void (*sakura_glTexParameterf)(GLenum, GLenum, GLfloat) = nullptr;
void (*sakura_glTexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid*) = nullptr;
void (*sakura_glTexEnvf)(GLenum, GLenum, GLfloat) = nullptr;
void (*sakura_glTexEnvi)(GLenum, GLenum, GLint) = nullptr;
void (*sakura_glPixelStorei)(GLenum, GLint) = nullptr;
void (*sakura_glEnableClientState)(GLenum) = nullptr;
void (*sakura_glDisableClientState)(GLenum) = nullptr;
void (*sakura_glVertexPointer)(GLint, GLenum, GLsizei, const GLvoid*) = nullptr;
void (*sakura_glColorPointer)(GLint, GLenum, GLsizei, const GLvoid*) = nullptr;
void (*sakura_glTexCoordPointer)(GLint, GLenum, GLsizei, const GLvoid*) = nullptr;
void (*sakura_glNormalPointer)(GLenum, GLsizei, const GLvoid*) = nullptr;
void (*sakura_glDrawElements)(GLenum, GLsizei, GLenum, const GLvoid*) = nullptr;
void (*sakura_glDrawArrays)(GLenum, GLint, GLsizei) = nullptr;
void (*sakura_glFogf)(GLenum, GLfloat) = nullptr;
void (*sakura_glFogi)(GLenum, GLint) = nullptr;
void (*sakura_glFogfv)(GLenum, const GLfloat*) = nullptr;
void (*sakura_glActiveTexture)(GLenum) = nullptr;
void (*sakura_glClientActiveTexture)(GLenum) = nullptr;
void (*sakura_glBindBuffer)(GLenum, GLuint) = nullptr;
GLenum (*sakura_glGetError)(void) = nullptr;
const GLubyte* (*sakura_glGetString)(GLenum) = nullptr;
void (*sakura_glReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, GLvoid*) = nullptr;

static bool s_ready = false;
static void* (*s_engineGetProc)(const char*) = nullptr;
static void* s_glHandles[4] = {};

void Sakura_GLES_SetEngineGetProc(void* (*fn)(const char*))
{
	s_engineGetProc = fn;
}

static void Sakura_OpenRendererLibs()
{
	if (s_glHandles[0] || s_glHandles[1] || s_glHandles[2])
		return;
	// Already-loaded renderer modules (RTLD_NOLOAD). Prefer these over GLESv1_CM.
	s_glHandles[0] = dlopen("libref_gl4es.so", RTLD_NOW | RTLD_NOLOAD);
	s_glHandles[1] = dlopen("libref_gles1.so", RTLD_NOW | RTLD_NOLOAD);
	s_glHandles[2] = dlopen("libref_gles3compat.so", RTLD_NOW | RTLD_NOLOAD);
	s_glHandles[3] = dlopen("libGL.so.1", RTLD_NOW | RTLD_NOLOAD);
}

static void* Sakura_LoadGL(const char* name)
{
	void* p = nullptr;
	if (s_engineGetProc)
		p = s_engineGetProc(name);
	if (p)
		return p;

	Sakura_OpenRendererLibs();
	for (void* h : s_glHandles)
	{
		if (!h)
			continue;
		p = dlsym(h, name);
		if (p)
			return p;
	}

	// Last resort: process global namespace (may still be GL4ES if exported).
	return dlsym(RTLD_DEFAULT, name);
}

static void* Sakura_LoadGL2(const char* a, const char* b)
{
	void* p = Sakura_LoadGL(a);
	if (!p && b)
		p = Sakura_LoadGL(b);
	return p;
}

bool Sakura_GLES_InitDispatch(void)
{
	if (s_ready)
		return true;

#define LOAD(ptr, name) do { ptr = (decltype(ptr))Sakura_LoadGL(name); } while (0)
#define LOAD2(ptr, a, b) do { ptr = (decltype(ptr))Sakura_LoadGL2(a, b); } while (0)

	LOAD(sakura_glEnable, "glEnable");
	LOAD(sakura_glDisable, "glDisable");
	LOAD(sakura_glIsEnabled, "glIsEnabled");
	LOAD(sakura_glGetIntegerv, "glGetIntegerv");
	LOAD(sakura_glGetFloatv, "glGetFloatv");
	LOAD(sakura_glGetBooleanv, "glGetBooleanv");
	LOAD(sakura_glGetTexEnviv, "glGetTexEnviv");
	LOAD(sakura_glViewport, "glViewport");
	LOAD(sakura_glScissor, "glScissor");
	LOAD(sakura_glClear, "glClear");
	LOAD(sakura_glClearColor, "glClearColor");
	LOAD(sakura_glBlendFunc, "glBlendFunc");
	LOAD(sakura_glDepthFunc, "glDepthFunc");
	LOAD(sakura_glDepthMask, "glDepthMask");
	LOAD(sakura_glColorMask, "glColorMask");
	LOAD(sakura_glCullFace, "glCullFace");
	LOAD(sakura_glFrontFace, "glFrontFace");
	LOAD(sakura_glAlphaFunc, "glAlphaFunc");
	LOAD(sakura_glShadeModel, "glShadeModel");
	LOAD(sakura_glMatrixMode, "glMatrixMode");
	LOAD(sakura_glLoadIdentity, "glLoadIdentity");
	LOAD(sakura_glLoadMatrixf, "glLoadMatrixf");
	LOAD(sakura_glPushMatrix, "glPushMatrix");
	LOAD(sakura_glPopMatrix, "glPopMatrix");
	LOAD2(sakura_glOrthof, "glOrthof", "glOrtho");
	LOAD(sakura_glColor4f, "glColor4f");
	LOAD(sakura_glColor4ub, "glColor4ub");
	LOAD(sakura_glLineWidth, "glLineWidth");
	LOAD(sakura_glPointSize, "glPointSize");
	LOAD(sakura_glBindTexture, "glBindTexture");
	LOAD(sakura_glGenTextures, "glGenTextures");
	LOAD(sakura_glDeleteTextures, "glDeleteTextures");
	LOAD(sakura_glTexParameteri, "glTexParameteri");
	LOAD(sakura_glTexParameterf, "glTexParameterf");
	LOAD(sakura_glTexImage2D, "glTexImage2D");
	LOAD(sakura_glTexEnvf, "glTexEnvf");
	LOAD(sakura_glTexEnvi, "glTexEnvi");
	LOAD(sakura_glPixelStorei, "glPixelStorei");
	LOAD(sakura_glEnableClientState, "glEnableClientState");
	LOAD(sakura_glDisableClientState, "glDisableClientState");
	LOAD(sakura_glVertexPointer, "glVertexPointer");
	LOAD(sakura_glColorPointer, "glColorPointer");
	LOAD(sakura_glTexCoordPointer, "glTexCoordPointer");
	LOAD(sakura_glNormalPointer, "glNormalPointer");
	LOAD(sakura_glDrawElements, "glDrawElements");
	LOAD(sakura_glDrawArrays, "glDrawArrays");
	LOAD(sakura_glFogf, "glFogf");
	LOAD(sakura_glFogi, "glFogi");
	LOAD(sakura_glFogfv, "glFogfv");
	LOAD2(sakura_glActiveTexture, "glActiveTexture", "glActiveTextureARB");
	LOAD2(sakura_glClientActiveTexture, "glClientActiveTexture", "glClientActiveTextureARB");
	LOAD2(sakura_glBindBuffer, "glBindBuffer", "glBindBufferOES");
	if (!sakura_glBindBuffer)
		sakura_glBindBuffer = (decltype(sakura_glBindBuffer))Sakura_LoadGL("glBindBufferARB");
	LOAD(sakura_glGetError, "glGetError");
	LOAD(sakura_glGetString, "glGetString");
	LOAD(sakura_glReadPixels, "glReadPixels");

#undef LOAD
#undef LOAD2

	s_ready = sakura_glEnable && sakura_glDisable && sakura_glBindTexture
		&& sakura_glViewport && sakura_glMatrixMode && sakura_glOrthof
		&& sakura_glDrawElements && sakura_glVertexPointer
		&& sakura_glEnableClientState && sakura_glGenTextures
		&& sakura_glTexImage2D && sakura_glGetIntegerv;
	return s_ready;
}

bool Sakura_GLES_IsReady(void)
{
	return s_ready;
}

#endif
