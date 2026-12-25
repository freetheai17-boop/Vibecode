#include "../../../client.h"

int StudioCheckBBox(void)
{
	if ((cvar.rage_active && cvar.rage_fov > 45) ||
		(cvar.legit[g_Local.weapon.m_iWeaponID].active && cvar.legit[g_Local.weapon.m_iWeaponID].fov > 45) ||
		(cvar.knifebot_active && cvar.knifebot_fov > 45))
		return 1;
	return g_Studio.StudioCheckBBox();
}

void StudioSetRemapColors(int top, int bottom)
{
	Sakura::Hitboxes::Get();
	g_Studio.StudioSetRemapColors(top, bottom);
}

void StudioDrawPoints()
{
	Sakura::Hands::Remove();
	g_Studio.StudioDrawPoints();
}

void HookStudioFunctions()
{
	if (!g_pStudio)
		return;

	// g_Studio already holds the original engine table copied by the host.
	g_pStudio->StudioEntityLight = Sakura::Light::Studio;
	g_pStudio->StudioDrawPoints = StudioDrawPoints;
	g_pStudio->StudioSetRemapColors = StudioSetRemapColors;
	g_pStudio->StudioCheckBBox = StudioCheckBBox;
}
