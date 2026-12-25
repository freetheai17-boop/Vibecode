#ifndef _CLIENT_
#define _CLIENT_

#pragma once

#pragma warning(disable:4005)
#pragma warning(disable:4018)
#pragma warning(disable:4244)
#pragma warning(disable:4715)
#pragma warning(disable:4819)
#pragma warning(disable:4996)
#pragma warning(disable:4700)
#pragma warning(disable:4305)
#pragma warning(disable:4410)
#pragma warning(disable:4409)
#pragma warning(disable:4002)

#define _CRT_SECURE_NO_WARNINGS

#define _USE_MATH_DEFINES
#define IMGUI_DEFINE_MATH_OPERATORS

#define ENTITY_TYPE_NORMAL 0
#define ENTITY_TYPE_PLAYER 1
#define DEFAULT_FAKE_LAG_HISTORY 0.0

#define SAKURA_ADDENTITY_CALL_ORIGINAL -1

#include "internal/platform.h"
#include "sakura_sdk.h"
#include "compat/engine_private.h"
#include "compat/bass_stub.h"
#include "compat/parsemsg.h"

namespace Sakura
{
	extern bool Unloading;
	extern char CheatDir[MAX_PATH];
	extern char HLDir[MAX_PATH];
	extern HINSTANCE Module;

	void Unload();
};

#include "other/smth/interface.h"

#include "imgui.h"
#include "imgui_impl_opengl2.h"
#include "imgui_internal.h"
#include "../libs/image/soil.h"

#include "compat/sakura_gl.h"

#include "features/visuals/menu/menu_widgets.h"

#include "other/smth/defs.h"
#include "helpers/stringfinder.h"
#include "helpers/trace.h"
#include "helpers/textures.h"
#include "helpers/log.h"
#include "helpers/anim.h"
#include "other/smth/keydefs.h"
#include "../libs/xor/xorstr.h"

extern "C" {
#include "lua.h"
#include "lualib.h"
#include "lauxlib.h"
}

#include "LuaBridge/Vector.h"
#include "LuaBridge/LuaBridge.h"
#include "features/lua/luabind.h"

#include "usermsg.h"
#include "internal/engine_stubs.h"
#include "internal/sakura_runtime.h"
#include "features/sound/soundesp.h"
#include "helpers/weapons.h"
#include "player.h"
#include "config/cvar.hpp"
#include "helpers/color.h"
#include "features/hns/strafe.h"
#include "features/hns/fastrun.h"
#include "features/hns/jumpbug.h"
#include "features/hns/bhop.h"
#include "features/hns/groundstrafe.h"
#include "features/misc/idhook.h"
#include "features/rage/autoroute.h"
#include "gui/gui.h"
#include "features/visuals/esp/esp.h"
#include "features/visuals/menu/menu.h"
#include "features/visuals/menu/tabs/menu_rage_tab.h"
#include "features/visuals/menu/tabs/menu_legit_tab.h"
#include "features/visuals/menu/tabs/menu_visuals_tab.h"
#include "features/visuals/menu/tabs/menu_misc_tab.h"
#include "features/visuals/menu/tabs/menu_colors_tab.h"
#include "features/misc/snapshot.h"
#include "features/aimbot.h"
#include "features/legit/laim.h"
#include "features/legit/trigger.h"
#include "features/legit/knife.h"
#include "features/rage/raim.h"
#include "features/rage/norecoil.h"
#include "features/rage/nospread.h"
#include "features/visuals/chams/studiomodelrender.h"
#include "features/visuals/chams/chams.h"
#include "features/visuals/local/skins/skins.h"
#include "features/sound/sound.h"
#include "features/visuals/esp/hitboxes.h"
#include "features/visuals/local/crosshair.h"
#include "features/visuals/local/tracegrenade.h"
#include "features/visuals/local/removals/fade.h"
#include "features/visuals/light/studio.h"
#include "features/visuals/light/light.h"
#include "features/visuals/toasts/toasts.h"
#include "gui/guiwindow.h"
#include "features/rage/antiaim.h"
#include "features/rage/fakelag.h"
#include "features/sound/killsound.h"
#include "features/misc/steamid.h"
#include "features/visuals/local/world/lightmap.h"
#include "features/visuals/local/world/sky.h"
#include "features/visuals/esp/radar.h"
#include "helpers/strings.h"
#include "features/visuals/local/skins/viewmodel.h"
#include "features/visuals/local/removals/hands.h"
#include "features/misc/afk.h"
#include "gui/guiwindowpop.h"
#include "features/visuals/local/thirdperson.h"
#include "features/visuals/esp/snaplines.h"
#include "features/misc/namestealer.h"
#include "features/misc/chatspammer.h"
#include "features/visuals/local/world/fog.h"
#include "features/visuals/local/fov.h"
#include "features/misc/skipframes.h"
#include "features/visuals/local/removals/scope.h"
#include "features/misc/fakelatency.h"
#include "features/visuals/local/world/deathmark.h"
#include "features/visuals/local/world/bullettrace.h"

void Sakura_SyncPlayersFromHud();
void Sakura_OnHUD_Redraw(float time, int intermission);
int Sakura_OnHUD_Key_Event(int down, int keynum, const char* pszCurrentBinding);
void Sakura_OnCL_CreateMove(float frametime, struct usercmd_s* cmd, int active);
void Sakura_OnHUD_PostRunCmd(struct local_state_s* from, struct local_state_s* to, struct usercmd_s* cmd, int runfuncs, double time, unsigned int random_seed);
void Sakura_OnHUD_PlayerMoveInit(struct playermove_s* ppmove);
void Sakura_OnHUD_ProcessPlayerState(struct entity_state_s* dst, const struct entity_state_s* src);
int Sakura_OnHUD_GetHullBounds(int hullnumber, float* mins, float* maxs);
int Sakura_OnCL_IsThirdPerson();
void Sakura_OnHUD_Frame(double time);
void Sakura_PreV_CalcRefdef(struct ref_params_s* pparams);
void Sakura_PostV_CalcRefdef(struct ref_params_s* pparams);
int Sakura_OnHUD_AddEntity(int type, struct cl_entity_s* ent, const char* modelname);
void Sakura_OnHUD_TempEntUpdate(double frametime, double client_time, double cl_gravity, struct tempent_s** ppTempEntFree, struct tempent_s** ppTempEntActive, int (*Callback_AddVisibleEntity)(struct cl_entity_s* pEntity), void (*Callback_TempEntPlaySound)(struct tempent_s* pTemp, float damp));
void Sakura_OnHUD_GetStudioModelInterface(struct engine_studio_api_s* pstudio, struct r_studio_interface_s* pinterface);

int Sakura_pfnDrawUnicodeCharacter(int x, int y, int ch, int r, int g, int b, unsigned int font);
void Sakura_pfnSPRSet(HSPRITE hPic, int r, int g, int b);
void Sakura_HookEventSound(void);
void Sakura_HookHudDraw(void);

extern cl_enginefunc_t* g_pEngine;
extern engine_studio_api_t* g_pStudio;
extern r_studio_interface_t* g_pInterface;
extern StudioModelRenderer_t* g_pStudioModelRenderer;
extern playermove_t* pmove;

extern CL_Move_t CL_Move_s;
extern PreS_DynamicSound_t PreS_DynamicSound_s;
extern cl_enginefunc_t g_Engine;
extern engine_studio_api_t g_Studio;
extern r_studio_interface_t g_Interface;
extern StudioModelRenderer_t g_StudioModelRenderer;

extern Netchan_TransmitBits_t Netchan_TransmitBits_s;
extern netchan_t* g_pNetchan;

extern Screenshot_t Screenshot_s;
extern Snapshot_t Snapshot_s;

extern client_state_t* client_state;
extern client_static_t* client_static;

extern DWORD HudRedraw;

#endif
