#ifdef SAKURA_INTERNAL

#include "hud.h"
#include "cl_util.h"
#include "sakura_api.h"

// Stock HUD handlers Sakura chains into after replacing the engine usermsg table.

static int SakuraHud_ResetHUD(const char *pszName, int iSize, void *pbuf)
{
	return gHUD.MsgFunc_ResetHUD(pszName, iSize, pbuf);
}

static int SakuraHud_TeamInfo(const char *pszName, int iSize, void *pbuf)
{
	return gHUD.m_Scoreboard.MsgFunc_TeamInfo(pszName, iSize, pbuf);
}

static int SakuraHud_DeathMsg(const char *pszName, int iSize, void *pbuf)
{
	return gHUD.m_DeathNotice.MsgFunc_DeathMsg(pszName, iSize, pbuf);
}

static int SakuraHud_ScoreAttrib(const char *pszName, int iSize, void *pbuf)
{
	return gHUD.m_Health.MsgFunc_ScoreAttrib(pszName, iSize, pbuf);
}

static int SakuraHud_ServerName(const char *pszName, int iSize, void *pbuf)
{
	return gHUD.MsgFunc_ServerName(pszName, iSize, pbuf);
}

static int SakuraHud_SetFOV(const char *pszName, int iSize, void *pbuf)
{
	return gHUD.MsgFunc_SetFOV(pszName, iSize, pbuf);
}

static int SakuraHud_MOTD(const char *pszName, int iSize, void *pbuf)
{
	return gHUD.m_MOTD.MsgFunc_MOTD(pszName, iSize, pbuf);
}

static int SakuraHud_Damage(const char *pszName, int iSize, void *pbuf)
{
	return gHUD.m_Health.MsgFunc_Damage(pszName, iSize, pbuf);
}

void Sakura_Host_BindUserMsgOriginals(void)
{
	Sakura_BindUserMsgOriginal("ResetHUD", SakuraHud_ResetHUD);
	Sakura_BindUserMsgOriginal("TeamInfo", SakuraHud_TeamInfo);
	Sakura_BindUserMsgOriginal("DeathMsg", SakuraHud_DeathMsg);
	Sakura_BindUserMsgOriginal("ScoreAttrib", SakuraHud_ScoreAttrib);
	Sakura_BindUserMsgOriginal("ServerName", SakuraHud_ServerName);
	Sakura_BindUserMsgOriginal("SetFOV", SakuraHud_SetFOV);
	Sakura_BindUserMsgOriginal("MOTD", SakuraHud_MOTD);
	Sakura_BindUserMsgOriginal("Damage", SakuraHud_Damage);
}

// Keep these in a host TU so the shared client .so always exports them
// (static sakura_internal alone may GC unreferenced symbols).
extern "C" int DLLEXPORT Sakura_CL_SendPacket(void)
{
	extern bool sakura_sendpacket;
	return sakura_sendpacket ? 1 : 0;
}

extern double Sakura_GetSpeedScale(void);

extern "C" double DLLEXPORT Sakura_CL_SpeedScale(void)
{
	double scale = Sakura_GetSpeedScale();
	if (scale <= 0.0)
		scale = 1.0;
	return scale;
}

#endif
