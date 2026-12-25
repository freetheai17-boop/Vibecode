#include "../../../../client.h"

void Sakura::Fog::Draw()
{
	if (!cvar.visual_fog)
		return;
	
	if (!Sakura::ScreenShot::IsVisuals())
		return;
#if defined(ANDROID) || defined(__ANDROID__) || defined(SAKURA_GLES)
	if (!Sakura_GLES_IsReady())
		return;
#endif

	GLfloat glColor[] = { cvar.visual_fog_color[0], cvar.visual_fog_color[1], cvar.visual_fog_color[2], cvar.visual_fog_color[3] };
	glEnable(GL_FOG);
	// GLES CM has no glFogi — engine GetProcAddress fails for it on gles1.
	if (sakura_glFogi)
		sakura_glFogi(GL_FOG_MODE, GL_EXP);
	else
		glFogf(GL_FOG_MODE, (GLfloat)GL_EXP);
	glFogf(GL_FOG_DENSITY, cvar.visual_fog_density / 10000.f);
	glFogfv(GL_FOG_COLOR, glColor);
}

void Sakura::Fog::Disable()
{
#if defined(ANDROID) || defined(__ANDROID__) || defined(SAKURA_GLES)
	if (!Sakura_GLES_IsReady())
		return;
#endif
	glDisable(GL_FOG);
}