#pragma once

// Android: never call into libGLESv1_CM while Xash renders via GL4ES/ref_gles*.
// All GL entry points are loaded from the active renderer through
// gRenderAPI.GL_GetProcAddress (with dlsym fallbacks).

#if defined(ANDROID) || defined(__ANDROID__) || defined(SAKURA_GLES)

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int   GLenum;
typedef unsigned char  GLboolean;
typedef unsigned int   GLbitfield;
typedef void           GLvoid;
typedef signed char    GLbyte;
typedef short          GLshort;
typedef int            GLint;
typedef int            GLsizei;
typedef unsigned char  GLubyte;
typedef unsigned short GLushort;
typedef unsigned int   GLuint;
typedef float          GLfloat;
typedef float          GLclampf;
typedef double         GLdouble;

#ifndef GL_FALSE
#define GL_FALSE 0
#define GL_TRUE  1
#endif

bool Sakura_GLES_InitDispatch(void);
bool Sakura_GLES_IsReady(void);
void Sakura_GLES_SetEngineGetProc(void* (*fn)(const char*));

// Function pointers (loaded at runtime).
extern void (*sakura_glEnable)(GLenum);
extern void (*sakura_glDisable)(GLenum);
extern GLboolean (*sakura_glIsEnabled)(GLenum);
extern void (*sakura_glGetIntegerv)(GLenum, GLint*);
extern void (*sakura_glGetFloatv)(GLenum, GLfloat*);
extern void (*sakura_glGetBooleanv)(GLenum, GLboolean*);
extern void (*sakura_glGetTexEnviv)(GLenum, GLenum, GLint*);
extern void (*sakura_glViewport)(GLint, GLint, GLsizei, GLsizei);
extern void (*sakura_glScissor)(GLint, GLint, GLsizei, GLsizei);
extern void (*sakura_glClear)(GLbitfield);
extern void (*sakura_glClearColor)(GLclampf, GLclampf, GLclampf, GLclampf);
extern void (*sakura_glBlendFunc)(GLenum, GLenum);
extern void (*sakura_glDepthFunc)(GLenum);
extern void (*sakura_glDepthMask)(GLboolean);
extern void (*sakura_glColorMask)(GLboolean, GLboolean, GLboolean, GLboolean);
extern void (*sakura_glCullFace)(GLenum);
extern void (*sakura_glFrontFace)(GLenum);
extern void (*sakura_glAlphaFunc)(GLenum, GLclampf);
extern void (*sakura_glShadeModel)(GLenum);
extern void (*sakura_glMatrixMode)(GLenum);
extern void (*sakura_glLoadIdentity)(void);
extern void (*sakura_glLoadMatrixf)(const GLfloat*);
extern void (*sakura_glPushMatrix)(void);
extern void (*sakura_glPopMatrix)(void);
extern void (*sakura_glOrthof)(GLfloat, GLfloat, GLfloat, GLfloat, GLfloat, GLfloat);
extern void (*sakura_glColor4f)(GLfloat, GLfloat, GLfloat, GLfloat);
extern void (*sakura_glColor4ub)(GLubyte, GLubyte, GLubyte, GLubyte);
extern void (*sakura_glLineWidth)(GLfloat);
extern void (*sakura_glPointSize)(GLfloat);
extern void (*sakura_glBindTexture)(GLenum, GLuint);
extern void (*sakura_glGenTextures)(GLsizei, GLuint*);
extern void (*sakura_glDeleteTextures)(GLsizei, const GLuint*);
extern void (*sakura_glTexParameteri)(GLenum, GLenum, GLint);
extern void (*sakura_glTexParameterf)(GLenum, GLenum, GLfloat);
extern void (*sakura_glTexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid*);
extern void (*sakura_glTexEnvf)(GLenum, GLenum, GLfloat);
extern void (*sakura_glTexEnvi)(GLenum, GLenum, GLint);
extern void (*sakura_glPixelStorei)(GLenum, GLint);
extern void (*sakura_glEnableClientState)(GLenum);
extern void (*sakura_glDisableClientState)(GLenum);
extern void (*sakura_glVertexPointer)(GLint, GLenum, GLsizei, const GLvoid*);
extern void (*sakura_glColorPointer)(GLint, GLenum, GLsizei, const GLvoid*);
extern void (*sakura_glTexCoordPointer)(GLint, GLenum, GLsizei, const GLvoid*);
extern void (*sakura_glNormalPointer)(GLenum, GLsizei, const GLvoid*);
extern void (*sakura_glDrawElements)(GLenum, GLsizei, GLenum, const GLvoid*);
extern void (*sakura_glDrawArrays)(GLenum, GLint, GLsizei);
extern void (*sakura_glFogf)(GLenum, GLfloat);
extern void (*sakura_glFogi)(GLenum, GLint);
extern void (*sakura_glFogfv)(GLenum, const GLfloat*);
extern void (*sakura_glActiveTexture)(GLenum);
extern void (*sakura_glClientActiveTexture)(GLenum);
extern void (*sakura_glBindBuffer)(GLenum, GLuint);
extern GLenum (*sakura_glGetError)(void);
extern const GLubyte* (*sakura_glGetString)(GLenum);
extern void (*sakura_glReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, GLvoid*);

#define glEnable              sakura_glEnable
#define glDisable             sakura_glDisable
#define glIsEnabled           sakura_glIsEnabled
#define glGetIntegerv         sakura_glGetIntegerv
#define glGetFloatv           sakura_glGetFloatv
#define glGetBooleanv         sakura_glGetBooleanv
#define glGetTexEnviv         sakura_glGetTexEnviv
#define glViewport            sakura_glViewport
#define glScissor             sakura_glScissor
#define glClear               sakura_glClear
#define glClearColor          sakura_glClearColor
#define glBlendFunc           sakura_glBlendFunc
#define glDepthFunc           sakura_glDepthFunc
#define glDepthMask           sakura_glDepthMask
#define glColorMask           sakura_glColorMask
#define glCullFace            sakura_glCullFace
#define glFrontFace           sakura_glFrontFace
#define glAlphaFunc           sakura_glAlphaFunc
#define glShadeModel          sakura_glShadeModel
#define glMatrixMode          sakura_glMatrixMode
#define glLoadIdentity        sakura_glLoadIdentity
#define glLoadMatrixf         sakura_glLoadMatrixf
#define glPushMatrix          sakura_glPushMatrix
#define glPopMatrix           sakura_glPopMatrix
#define glOrtho               sakura_glOrthof
#define glOrthof              sakura_glOrthof
#define glColor4f             sakura_glColor4f
#define glColor4ub            sakura_glColor4ub
#define glLineWidth           sakura_glLineWidth
#define glPointSize           sakura_glPointSize
#define glBindTexture         sakura_glBindTexture
#define glGenTextures         sakura_glGenTextures
#define glDeleteTextures      sakura_glDeleteTextures
#define glTexParameteri       sakura_glTexParameteri
#define glTexParameterf       sakura_glTexParameterf
#define glTexImage2D          sakura_glTexImage2D
#define glTexEnvf             sakura_glTexEnvf
#define glTexEnvi             sakura_glTexEnvi
#define glPixelStorei         sakura_glPixelStorei
#define glEnableClientState   sakura_glEnableClientState
#define glDisableClientState  sakura_glDisableClientState
#define glVertexPointer       sakura_glVertexPointer
#define glColorPointer        sakura_glColorPointer
#define glTexCoordPointer     sakura_glTexCoordPointer
#define glNormalPointer       sakura_glNormalPointer
#define glDrawElements        sakura_glDrawElements
#define glDrawArrays          sakura_glDrawArrays
#define glFogf                sakura_glFogf
#define glFogi                sakura_glFogi
#define glFogfv               sakura_glFogfv
#define glGetError            sakura_glGetError
#define glGetString           sakura_glGetString
#define glReadPixels          sakura_glReadPixels

#ifdef __cplusplus
}
#endif

#endif // ANDROID / SAKURA_GLES
