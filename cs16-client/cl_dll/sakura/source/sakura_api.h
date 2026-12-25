#pragma once

// Thin public API for wiring Sakura into cs16-client exports.
// Implementation lives in sakura/source (client.cpp + internal/).

#ifndef SAKURA_ADDENTITY_CALL_ORIGINAL
#define SAKURA_ADDENTITY_CALL_ORIGINAL -1
#endif

struct cl_enginefuncs_s;
struct playermove_s;
struct usercmd_s;
struct local_state_s;
struct entity_state_s;
struct ref_params_s;
struct cl_entity_s;
struct tempent_s;
struct engine_studio_api_s;
struct r_studio_interface_s;

typedef struct cl_enginefuncs_s cl_enginefunc_t;

#ifdef __cplusplus
extern "C++" {
#endif

void Sakura_Init();
void Sakura_SyncPlayersFromHud(); // cl_dll/sakura_player_hud_bridge.cpp
void Sakura_Shutdown();
void Sakura_VidInit();

void Sakura_OnHUD_Redraw(float time, int intermission);
// Return 0 to swallow the key, 1 to let the engine process it.
int Sakura_OnHUD_Key_Event(int down, int keynum, const char *pszCurrentBinding);
void Sakura_OnCL_CreateMove(float frametime, struct usercmd_s *cmd, int active);
void Sakura_OnHUD_PostRunCmd(struct local_state_s *from, struct local_state_s *to, struct usercmd_s *cmd, int runfuncs, double time, unsigned int random_seed);
void Sakura_OnHUD_PlayerMoveInit(struct playermove_s *ppmove);
void Sakura_OnHUD_ProcessPlayerState(struct entity_state_s *dst, const struct entity_state_s *src);
// Called after defaults are filled; may tweak hulls.
int Sakura_OnHUD_GetHullBounds(int hullnumber, float *mins, float *maxs);
// Return -1 to keep host result, otherwise 0/1 override.
int Sakura_OnCL_IsThirdPerson();
void Sakura_OnHUD_Frame(double time);
void Sakura_PreV_CalcRefdef(struct ref_params_s *pparams);
void Sakura_PostV_CalcRefdef(struct ref_params_s *pparams);
// Return SAKURA_ADDENTITY_CALL_ORIGINAL to continue host logic, else use return value.
int Sakura_OnHUD_AddEntity(int type, struct cl_entity_s *ent, const char *modelname);
void Sakura_OnHUD_TempEntUpdate(double frametime, double client_time, double cl_gravity,
	struct tempent_s **ppTempEntFree, struct tempent_s **ppTempEntActive,
	int (*Callback_AddVisibleEntity)(struct cl_entity_s *pEntity),
	void (*Callback_TempEntPlaySound)(struct tempent_s *pTemp, float damp));
void Sakura_OnHUD_GetStudioModelInterface(struct engine_studio_api_s *pstudio, struct r_studio_interface_s *pinterface);

// Called from CStudioModelRenderer::StudioRenderModel when SAKURA_INTERNAL.
void Sakura_Chams_Studio(void);

// Bind stock HUD usermsg handlers so Sakura can chain after replacing them.
typedef int (*Sakura_UserMsgFn)(const char *pszName, int iSize, void *pbuf);
void Sakura_BindUserMsgOriginal(const char *name, Sakura_UserMsgFn fn);
void Sakura_Host_BindUserMsgOriginals(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
// Optional exports resolved by Xash for fakelag / speedhack (C linkage for dlsym).
int Sakura_CL_SendPacket(void);
double Sakura_CL_SpeedScale(void);
#ifdef __cplusplus
}
#endif
