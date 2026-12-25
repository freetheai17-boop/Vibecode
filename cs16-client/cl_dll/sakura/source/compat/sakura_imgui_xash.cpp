#include "../client.h"

#if defined(ANDROID) || defined(__ANDROID__) || defined(SAKURA_GLES)
#include "../../../common/render_api.h"
#include "sakura_gles_dispatch.h"

extern render_api_t gRenderAPI;

static void* Sakura_EngineGLGetProc(const char* name)
{
	if (gRenderAPI.GL_GetProcAddress)
		return gRenderAPI.GL_GetProcAddress(name);
	return nullptr;
}

void Sakura_Xash_BindGLDispatch()
{
	Sakura_GLES_SetEngineGetProc(Sakura_EngineGLGetProc);
	Sakura_GLES_InitDispatch();
}

static void Sakura_EnsureGLDispatch()
{
	Sakura_Xash_BindGLDispatch();
}

static void Sakura_ForceTMU0()
{
	if (gRenderAPI.GL_SelectTexture)
		gRenderAPI.GL_SelectTexture(0);
	if (sakura_glActiveTexture)
		sakura_glActiveTexture(GL_TEXTURE0);
	if (sakura_glClientActiveTexture)
		sakura_glClientActiveTexture(GL_TEXTURE0);
}

static void Sakura_UnbindVBOs()
{
	if (sakura_glBindBuffer)
	{
		sakura_glBindBuffer(GL_ARRAY_BUFFER, 0);
		sakura_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	}
}

// Engine GL_CleanUpTextureUnits walks FROM activeTMU downward. Must select the
// highest valid unit first or only TMU0 is scrubbed (lightmap TMU1+ stays hot).
// Never hardcode TMU 3 — gles1 reports GL_MAX_TEXTURE_UNITS=2 and SelectTexture(3)
// is rejected ("bad tmu state 3"), so cleanup never runs across all units.
static void Sakura_ScrubAllTextureUnits()
{
	if (!gRenderAPI.GL_CleanUpTextureUnits)
		return;

	int maxUnits = 2;
	if (gRenderAPI.RenderGetParm)
	{
		const int n = (int)gRenderAPI.RenderGetParm(PARM_MAX_IMAGE_UNITS, 0);
		if (n > 0)
			maxUnits = n;
	}
	if (maxUnits < 1)
		maxUnits = 1;

	if (gRenderAPI.GL_SelectTexture)
		gRenderAPI.GL_SelectTexture(maxUnits - 1);
	gRenderAPI.GL_CleanUpTextureUnits(0);
	if (gRenderAPI.GL_TexMatrixIdentity)
		gRenderAPI.GL_TexMatrixIdentity();
	Sakura_ForceTMU0();
}

void Sakura_Xash_PrepareGLForImGui()
{
	Sakura_EnsureGLDispatch();
	if (!Sakura_GLES_IsReady())
		return;

	Sakura_ForceTMU0();
	Sakura_UnbindVBOs();
	Sakura_ScrubAllTextureUnits();

	glDisable(GL_SCISSOR_TEST);
	glDisable(GL_ALPHA_TEST);
	glDisable(GL_FOG);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_STENCIL_TEST);
	glEnable(GL_TEXTURE_2D);
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	glMatrixMode(GL_MODELVIEW);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glDepthMask(GL_FALSE);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
}

void Sakura_Xash_InvalidateGLAfterImGui()
{
	if (!Sakura_GLES_IsReady())
		return;

	Sakura_UnbindVBOs();
	glBindTexture(GL_TEXTURE_2D, 0);
	glDisable(GL_SCISSOR_TEST);
	glDisableClientState(GL_VERTEX_ARRAY);
	glDisableClientState(GL_COLOR_ARRAY);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glDisableClientState(GL_NORMAL_ARRAY);
	glDisable(GL_FOG);

	Sakura_ScrubAllTextureUnits();
	if (gRenderAPI.GL_Bind)
		gRenderAPI.GL_Bind(0, 0);

	glMatrixMode(GL_MODELVIEW);
	glDisable(GL_SCISSOR_TEST);
	glDisable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);
	glEnable(GL_ALPHA_TEST);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glColor4f(1.f, 1.f, 1.f, 1.f);
}

#else

void Sakura_Xash_BindGLDispatch()
{
}

void Sakura_Xash_PrepareGLForImGui()
{
}

void Sakura_Xash_InvalidateGLAfterImGui()
{
}

#endif
