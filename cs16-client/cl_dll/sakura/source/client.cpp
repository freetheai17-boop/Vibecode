#include "client.h"
#include "sakura_api.h"
#include "compat/sakura_imgui_xash.h"

cl_enginefunc_t* g_pEngine;
engine_studio_api_t* g_pStudio;
r_studio_interface_t* g_pInterface;
StudioModelRenderer_t* g_pStudioModelRenderer;

CL_Move_t CL_Move_s;
PreS_DynamicSound_t PreS_DynamicSound_s;
cl_enginefunc_t g_Engine;
engine_studio_api_t g_Studio;
r_studio_interface_t g_Interface;
StudioModelRenderer_t g_StudioModelRenderer;

netchan_t* g_pNetchan;
Netchan_TransmitBits_t Netchan_TransmitBits_s;

Screenshot_t Screenshot_s;
Snapshot_t Snapshot_s;

client_state_t* client_state;
client_static_t* client_static;

DWORD HudRedraw;

static void FakeLagHistory(const cl_entity_s* ent, const float flTime)
{
	std::array<int, HISTORY_MAX> m_iHistory;
	const int m_flTime = (int)flTime;

	m_iHistory[m_flTime] = (ent->current_position + HISTORY_MAX - m_flTime) % HISTORY_MAX;

	memcpy(&g_Player[ent->index].playerHistory, ent, sizeof(*ent));
	g_Player[ent->index].playerHistory.curstate.weaponmodel = -1;
	VectorCopy(ent->ph[m_iHistory[m_flTime]].angles, g_Player[ent->index].playerHistory.angles);
	VectorCopy(ent->ph[m_iHistory[m_flTime]].origin, g_Player[ent->index].playerHistory.origin);
	g_Engine.CL_CreateVisibleEntity(ENTITY_TYPE_NORMAL, &g_Player[ent->index].playerHistory);
}

void Sakura_OnHUD_Redraw(float time, int intermission)
{
	(void)time;
	(void)intermission;

	Sakura_UpdateEngineStubs();
	Sakura_SyncPlayersFromHud();
	HudRedraw = GetTickCount();
#if defined(ANDROID) || defined(__ANDROID__) || defined(SAKURA_GLES)
	Sakura_Xash_BindGLDispatch();
#endif
	DrawOverviewLayer();
	KzFameCount();
	Sakura_RenderMenu();
	// Fog left enabled leaks into later world/ImGui passes on GLES.
	Sakura::Fog::Disable();

	if (Sakura::Unloading)
	{
		Sakura::Unloading = false;
		Sakura::Unload();
	}
}

int Sakura_OnHUD_Key_Event(int down, int keynum, const char* pszCurrentBinding)
{
	(void)pszCurrentBinding;

	bool keystrafetoggle	= keynum == cvar.kz_strafe_toggle_key;
	bool thirdpersonkey		= keynum == cvar.misc_thirdperson_key;
	bool keyrush			= cvar.speedhack_active && keynum == cvar.route_rush_key;
	bool keystrafe			= cvar.kz_strafe && keynum == cvar.kz_strafe_key;
	bool keyfast			= cvar.kz_fast_run && keynum == cvar.kz_fastrun_key;
	bool keygstrafe			= cvar.kz_ground_strafe && keynum == cvar.kz_ground_strafe_key;
	bool keybhop			= cvar.kz_bhop && keynum == cvar.kz_bhop_key;
	bool keyjump			= cvar.kz_jump_bug && keynum == cvar.kz_jumpbug_key;
	bool keyrage			= cvar.rage_active && !cvar.rage_auto_fire && !cvar.rage_always_fire && keynum == cvar.rage_auto_fire_key;
	bool keylegit			= !cvar.rage_active && cvar.legit[g_Local.weapon.m_iWeaponID].active && IsCurWeaponGun() && keynum == cvar.legit_key;
	bool keylegittrigger	= !cvar.rage_active && cvar.legit[g_Local.weapon.m_iWeaponID].trigger_active && IsCurWeaponGun() && keynum == cvar.legit_trigger_key;
	// F11 is primary; Insert / F10 / F12 are Android external-keyboard fallbacks
	// (some devices swallow F11 or never deliver it to the activity).
	bool keymenu = keynum == cvar.gui_key
		|| keynum == K_F11
		|| keynum == K_INS
		|| keynum == K_F10
		|| keynum == K_F12;

	if (keynum >= 0 && keynum < 256)
		keysmenu[keynum] = down;

	if (keymenu && down)
	{
		bShowMenu = !bShowMenu;

		if (!bShowMenu && cvar.misc_auto_config_save)
			SaveCvar();

		return 0;
	}

	if (bShowMenu && GetTickCount() - HudRedraw <= 100)
		return 0;

	for (size_t i = 0; i < Sakura::Lua::scripts.size(); ++i)
	{
		auto& script = Sakura::Lua::scripts[i];

		if (!script.HasCallback(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_CLIENT_BIND))
			continue;

		auto& callbacks = script.GetCallbacks(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_CLIENT_BIND);
		for (const auto& callback : callbacks)
		{
			try
			{
				callback(down, keynum);
			}
			catch (luabridge::LuaException const& error)
			{
				if (script.GetState())
				{
					Sakura::Lua::Error("Error has occured in the lua \"On Key Bind\" script: %s", error.what());
					script.RemoveAllCallbacks();
				}
			}
		}
	}

	if (Sakura::Player::Local::IsAlive())
	{
		if (keystrafetoggle && down)
		{
			Sakura::HNS::Strafe::Active = !Sakura::HNS::Strafe::Active;
			Toast::Create(3, "Strafe %s", Sakura::HNS::Strafe::Active ? "activated" : "deactivated");
		}

		if (thirdpersonkey && down)
		{
			cvar.visual_chase_cam = !cvar.visual_chase_cam;
			Toast::Create(3, "Third person %s", cvar.visual_chase_cam ? "activated" : "deactivated");
		}

		if (keyrush)
		{
			if (down)
			{
				if (cvar.route_activate) cvar.route_auto = 1;
				cvar.misc_wav_speed = cvar.speedhack_speed;
			}
			else
			{
				if (cvar.route_activate) cvar.route_auto = 0;
				cvar.misc_wav_speed = 1;
			}
		}

		if (keystrafe)
			Sakura::HNS::Strafe::Active = down;

		if (keyfast)
			Sakura::HNS::Fastrun::Active = down;

		if (keygstrafe)
			Sakura::HNS::Groundstrafe::Active = down;

		if (keybhop)
			Sakura::HNS::BunnyHop::Active = down;

		if (keyjump)
			Sakura::HNS::Jumpbug::Active = down;

		if (keyrage)
			Sakura::Aimbot::Rage::RageKeyStatus = down;

		if (keylegit)
			Sakura::Aimbot::Legit::LegitKeyStatus = down;

		if (keylegittrigger && down)
		{
			Sakura::Triggerbot::TriggerKeyStatus = !Sakura::Triggerbot::TriggerKeyStatus;
			Toast::Create(3, "Trigger %s", Sakura::Triggerbot::TriggerKeyStatus ? "activated" : "deactivated");
		}

		if ((keystrafe || keyfast || keygstrafe || keybhop || keyjump || keyrage || keylegittrigger || keylegit || keyrush) && down)
			return 0;
	}

	return 1;
}

void Sakura_OnCL_CreateMove(float frametime, usercmd_s* cmd, int active)
{
	// CRITICAL: fakelag / perfect-silent / HNS psilent call bSendpacket(false) for
	// one frame. Without resetting here, sakura_sendpacket stays false forever and
	// Xash holds every outbound packet — acks stall, the reliable window freezes,
	// and the client never applies later ScoreInfo/entity updates after the first
	// snapshot (frozen TAB, frozen players, menuselect never reaches the server).
	bSendpacket(true);

	Sakura_UpdateEngineStubs();
	AdjustSpeed(cvar.misc_wav_speed);
	Sakura::Player::Local::Update(frametime, cmd);

	g_Sequences.Update();

	// Menu owns the mouse: freeze combat input and skip aim/movement hacks.
	if (bShowMenu)
	{
		if (cmd)
			cmd->buttons &= ~(IN_ATTACK | IN_ATTACK2);
		return;
	}

	if (Sakura::Player::Local::IsAlive())
	{
		UpdateWeaponData();
		Sakura::Aimbot::Logic(cmd);
		ContinueFire(cmd);
		ItemPostFrame(cmd);
		NoRecoil(cmd);
		NoSpread(cmd);
		Route(cmd);
		AntiAim::Local(cmd);
		FakeLag(frametime, cmd);
		Sakura::Name::Stealer();

		// HNS keys default to -1 (unbound). On Android there is often no
		// hold-key; treat unbound as "checkbox enables the feature".
		if (cvar.kz_bhop && cvar.kz_bhop_key < 0)
			Sakura::HNS::BunnyHop::Active = true;
		if (cvar.kz_jump_bug && cvar.kz_jumpbug_key < 0)
			Sakura::HNS::Jumpbug::Active = true;
		if (cvar.kz_ground_strafe && cvar.kz_ground_strafe_key < 0)
			Sakura::HNS::Groundstrafe::Active = true;
		if (cvar.kz_fast_run && cvar.kz_fastrun_key < 0)
			Sakura::HNS::Fastrun::Active = true;
		if (cvar.kz_strafe && cvar.kz_strafe_key < 0)
			Sakura::HNS::Strafe::Active = true;

		Sakura::HNS::BunnyHop::Logic(cmd);
		Sakura::HNS::Jumpbug::Logic(frametime, cmd);
		Sakura::HNS::Groundstrafe::Logic(cmd);
		Sakura::HNS::Fastrun::Logic(cmd);
		Sakura::HNS::Strafe::Logic(cmd);

		if (Sakura::Player::Local::InGame())
		{
			Sakura::Fakelatency::Logic();

			if (cvar.visual_weapon_noanim)
				g_Engine.pfnWeaponAnim(0, 0);
		}
	}

	Kz(frametime, cmd);
	Sakura::AntiAfk::Run(cmd);
	BulletTrace::Local(cmd);
	Sakura::ChatSpammer::Logic();

	for (size_t i = 0; i < Sakura::Lua::scripts.size(); ++i)
	{
		auto& script = Sakura::Lua::scripts[i];

		if (!script.HasCallback(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_CLIENT_MOVE))
			continue;

		auto& callbacks = script.GetCallbacks(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_CLIENT_MOVE);
		for (const auto& callback : callbacks)
		{
			try
			{
				callback(frametime, cmd, active);
			}
			catch (luabridge::LuaException const& error)
			{
				if (script.GetState())
				{
					Sakura::Lua::Error("Error has occured in the lua \"On Create Move\" script: %s", error.what());
					script.RemoveAllCallbacks();
				}
			}
		}
	}
}

void Sakura_OnHUD_PostRunCmd(local_state_s* from, local_state_s* to, usercmd_s* cmd, int runfuncs, double time, unsigned int random_seed)
{
	ItemPreFrame(from, to, cmd, runfuncs, time, random_seed);
}

void Sakura_OnHUD_PlayerMoveInit(playermove_s* ppmove)
{
	pmove = ppmove;
	sakura_pmove = ppmove;
	Sakura::Texture::PM_InitTextureTypes(ppmove);
}

void Sakura_OnHUD_ProcessPlayerState(entity_state_s* dst, const entity_state_s* src)
{
	// Never mutate `src`: the engine passes cls.packet_entities[] which is the
	// delta baseline for later frames. const_cast writes corrupted hulls into
	// that ring and broke subsequent entity/playerstate application.
	(void)src;
	if (!dst)
		return;

	for (size_t i = 0; i < 3; ++i)
		dst->mins[i] = i == 2 ? -36.f : -16.f;

	for (size_t i = 0; i < 3; ++i)
		dst->maxs[i] = i == 2 ? 36.f : 16.f;
}

int Sakura_OnHUD_GetHullBounds(int hullnum, float* mins, float* maxs)
{
	(void)mins;
	if (hullnum == 1 && maxs)
		maxs[2] = 32.0f;

	return 1;
}

int Sakura_OnCL_IsThirdPerson()
{
	if (cvar.visual_chase_cam && Sakura::Player::Local::IsAlive() && Sakura::ScreenShot::IsVisuals())
		return 1;

	return -1;
}

void Sakura_OnHUD_Frame(double time)
{
	(void)time;
	Sakura_UpdateEngineStubs();
#if defined(ANDROID) || defined(__ANDROID__) || defined(SAKURA_GLES)
	Sakura_Xash_BindGLDispatch();
#endif
	SetSkins();
	Sakura::ScreenShot::Run();
	Sakura::Sky::ChangeTexture();
	Sakura::Fade::Logic();
	Sakura::Map::Light();
	Sakura::Fog::Draw();

	PlayerAim.deque::clear();
	PlayerBone.deque::clear();
	PlayerHitbox.deque::clear();
	PlayerEsp.deque::clear();
	WorldEsp.deque::clear();
	WorldEspPrev.deque::clear();
	WorldBone.deque::clear();
	WorldHitbox.deque::clear();
	PlayerHitboxNum.deque::clear();
	Snaplines::Clear();
}

void Sakura_PreV_CalcRefdef(ref_params_s* pparams)
{
	if (!pparams)
		return;

	g_Local.vPunchangle = pparams->punchangle;
	g_Local.vPrevForward = pparams->forward;
	g_Local.iPrevHealth = pparams->health;
	V_CalcRefdefRecoil(pparams);

	if (cvar.rage_active && cvar.rage_no_spread && cvar.rage_no_spread_visual && IsCurWeaponGun())
	{
		pparams->punchangle[0] += g_Local.vNoSpreadAngle[0] * 2;
		pparams->punchangle[1] += g_Local.vNoSpreadAngle[1] * 2;
		pparams->punchangle[2] += g_Local.vNoSpreadAngle[2] * 2;
	}
}

void Sakura_PostV_CalcRefdef(ref_params_s* pparams)
{
	if (!pparams)
		return;

	g_Local.vPostForward = pparams->forward;
	g_Local.iPostHealth = pparams->health;
	GetRadarAngle(pparams);
	ViewModelFov(pparams);
	Sakura::Thirdperson::Logic(pparams);
}

typedef void (*Sakura_EV_PlaySound_t)(int ent, float* origin, int channel, const char* sample, float volume, float attenuation, int fFlags, int pitch);
static Sakura_EV_PlaySound_t s_origEV_PlaySound = nullptr;

static void Sakura_PreS_FromEV(int entid, DWORD entchannel, char* szSoundFile, float* fOrigin, float fVolume, float fAttenuation, int iTimeOff, int iPitch)
{
	if (s_origEV_PlaySound)
		s_origEV_PlaySound(entid, fOrigin, (int)entchannel, szSoundFile, fVolume, fAttenuation, iTimeOff, iPitch);
}

static void Sakura_EV_PlaySound(int ent, float* origin, int channel, const char* sample, float volume, float attenuation, int fFlags, int pitch)
{
	Sakura::Esp::DynamicSound(ent, (DWORD)channel, const_cast<char*>(sample), origin, volume, attenuation, fFlags, pitch);
}

void Sakura_HookEventSound(void)
{
	if (!g_Engine.pEventAPI || !g_Engine.pEventAPI->EV_PlaySound)
		return;
	if (s_origEV_PlaySound)
		return;

	s_origEV_PlaySound = g_Engine.pEventAPI->EV_PlaySound;
	PreS_DynamicSound_s = Sakura_PreS_FromEV;
	g_Engine.pEventAPI->EV_PlaySound = Sakura_EV_PlaySound;
	if (gEngfuncs.pEventAPI)
		gEngfuncs.pEventAPI->EV_PlaySound = Sakura_EV_PlaySound;
}

static int (*s_origVGUI2DrawCharacterAdd)(int, int, int, int, int, int, unsigned int) = nullptr;
static void (*s_origSPR_Set)(HSPRITE, int, int, int) = nullptr;

void Sakura_HookHudDraw(void)
{
	if (g_Engine.pfnVGUI2DrawCharacterAdd && !s_origVGUI2DrawCharacterAdd)
	{
		s_origVGUI2DrawCharacterAdd = g_Engine.pfnVGUI2DrawCharacterAdd;
		g_Engine.pfnVGUI2DrawCharacterAdd = Sakura_pfnDrawUnicodeCharacter;
		if (gEngfuncs.pfnVGUI2DrawCharacterAdd)
			gEngfuncs.pfnVGUI2DrawCharacterAdd = Sakura_pfnDrawUnicodeCharacter;
	}
	if (g_Engine.pfnSPR_Set && !s_origSPR_Set)
	{
		s_origSPR_Set = g_Engine.pfnSPR_Set;
		g_Engine.pfnSPR_Set = Sakura_pfnSPRSet;
		if (gEngfuncs.pfnSPR_Set)
			gEngfuncs.pfnSPR_Set = Sakura_pfnSPRSet;
	}
}

int Sakura_OnHUD_AddEntity(int type, cl_entity_s* ent, const char* modelname)
{
	(void)type;

	if (cvar.visual_nosmoke && modelname &&
		(strstr(modelname, "smoke") || strstr(modelname, "gas_puff") || strstr(modelname, "black_smoke")))
		return 0;

	if (!Sakura::ScreenShot::IsVisuals())
		return SAKURA_ADDENTITY_CALL_ORIGINAL;

	bool isPlayer = false;
	bool isLocalPlayer = false;

	if (ent && ent->player)
	{
		const int playerIndex = ent->index;

		if (cvar.visual_deathmark_enable && g_Player[playerIndex].deathMark)
			DeathMark::Create(ent);

		isPlayer = pmove && Sakura::Player::IsAlive(playerIndex) && playerIndex != pmove->player_index + 1;
		isLocalPlayer = pmove && Sakura::Player::Local::IsAlive() && playerIndex == pmove->player_index + 1;
	}

	if (isLocalPlayer && cvar.visual_chase_cam)
	{
		if (cvar.visual_fakelag_history_local)
			FakeLagHistory(ent, DEFAULT_FAKE_LAG_HISTORY);

		if (cvar.rage_antiaim_active && cvar.aa_roll_active)
		{
			AntiAim::Entity(ent);
			g_Engine.CL_CreateVisibleEntity(ENTITY_TYPE_PLAYER, ent);
			return 0;
		}
	}

	if (isPlayer && !(cvar.visual_idhook_only && IdHook::FirstKillPlayer[ent->index] == IDHOOK_PLAYER_OFF))
	{
		const int playerIndex = ent->index;

		// Never treat unassigned/spectator (team 0) as "same team".
		if (cvar.visual_dont_render_players && Sakura::Player::SameTeamAsLocal(playerIndex))
			return 0;

		if (!cvar.visual_visual_team && Sakura::Player::SameTeamAsLocal(playerIndex))
			return SAKURA_ADDENTITY_CALL_ORIGINAL;

		if (cvar.misc_fakelatency)
		{
			Vector entTempOrigin;
			if (Sakura::Backtrack::Player(ent, g_Local.sLerpMSec, entTempOrigin))
			{
				memcpy(&g_Player[ent->index].playerHistory, ent, sizeof(*ent));
				VectorCopy(entTempOrigin, g_Player[ent->index].playerHistory.origin);
				g_Engine.CL_CreateVisibleEntity(ENTITY_TYPE_NORMAL, &g_Player[playerIndex].playerHistory);
			}
		}

		BulletTrace::Enemy(ent);
	}

	for (size_t i = 0; i < Sakura::Lua::scripts.size(); ++i)
	{
		auto& script = Sakura::Lua::scripts[i];

		if (!script.HasCallback(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_ADDENTITY))
			continue;

		auto& callbacks = script.GetCallbacks(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_ADDENTITY);
		for (const auto& callback : callbacks)
		{
			try
			{
				callback(ent ? ent->index : 0, ent ? ent->player : 0, ent ? ent->origin : nullptr, ent ? ent->angles : nullptr);
			}
			catch (luabridge::LuaException const& error)
			{
				Sakura::Lua::Error("Error has occured in the lua \"On Add Entity\" script: %s", error.what());
				script.RemoveAllCallbacks();
			}
		}
	}

	return SAKURA_ADDENTITY_CALL_ORIGINAL;
}

void Sakura_OnHUD_TempEntUpdate(double frametime, double client_time, double cl_gravity, tempent_s** ppTempEntFree, tempent_s** ppTempEntActive,
	int(*Callback_AddVisibleEntity)(cl_entity_s* pEntity), void(*Callback_TempEntPlaySound)(tempent_s* pTemp, float damp))
{
	(void)frametime;
	(void)client_time;
	(void)cl_gravity;
	(void)ppTempEntFree;
	(void)Callback_AddVisibleEntity;
	(void)Callback_TempEntPlaySound;

	if (cvar.visual_nosmoke && ppTempEntActive && *ppTempEntActive)
	{
		for (tempent_s* tent = *ppTempEntActive; tent; tent = tent->next)
		{
			const char* name = tent->entity.model ? tent->entity.model->name : nullptr;
			const bool smokeName = name && (strstr(name, "smoke") || strstr(name, "gas_puff") || strstr(name, "black_smoke"));
			if (smokeName || (tent->flags & FTENT_SMOKETRAIL))
				tent->die = client_time;
		}
	}

	if (!Sakura::ScreenShot::IsVisuals())
		return;

	Sakura::DynamicLight::Draw();
}

int Sakura_pfnDrawUnicodeCharacter(int x, int y, int ch, int r, int g, int b, unsigned int font)
{
	if (cvar.visual_hud_clear)
		return 1;

	if (s_origVGUI2DrawCharacterAdd)
		return s_origVGUI2DrawCharacterAdd(x, y, ch, r, g, b, font);
	return 1;
}

void Sakura_pfnSPRSet(HSPRITE hPic, int r, int g, int b)
{
	if (cvar.visual_hud && Sakura::ScreenShot::IsVisuals() && (int)hPic != 13 && (int)hPic != 12)
	{
		ImRGBA color = Sakura::Colors::GetCustomizedColor(cvar.visual_hud_color, cvar.rainbow_hud);

		r = (int)(color.r * 255);
		g = (int)(color.g * 255);
		b = (int)(color.b * 255);
	}

	if (s_origSPR_Set)
		s_origSPR_Set(hPic, r, g, b);
}

void Sakura_OnHUD_GetStudioModelInterface(engine_studio_api_s* pstudio, r_studio_interface_s* pinterface)
{
	if (pstudio)
	{
		// Save originals first, then wrap the live table the host uses.
		g_pStudio = pstudio;
		g_Studio = *pstudio;
		HookStudioFunctions();
	}
	if (pinterface)
	{
		g_pInterface = pinterface;
		g_Interface = *pinterface;
		HookStudiModelRendererFunctions();
	}
}

void Sakura_Chams_Studio(void)
{
	Sakura::Chams::Studio();
}

void Sakura_BindUserMsgOriginal(const char* name, Sakura_UserMsgFn fn)
{
	if (!name || !fn)
		return;
	if (!strcmp(name, "ResetHUD")) Sakura::Message::User::pResetHUD = fn;
	else if (!strcmp(name, "TeamInfo")) Sakura::Message::User::pTeamInfo = fn;
	else if (!strcmp(name, "DeathMsg")) Sakura::Message::User::pDeathMsg = fn;
	else if (!strcmp(name, "ScoreAttrib")) Sakura::Message::User::pScoreAttrib = fn;
	else if (!strcmp(name, "ServerName")) Sakura::Message::User::pServerName = fn;
	else if (!strcmp(name, "SetFOV")) Sakura::Message::User::pSetFOV = fn;
	else if (!strcmp(name, "MOTD")) Sakura::Message::User::pMOTD = fn;
	else if (!strcmp(name, "Damage")) Sakura::Message::User::pDamage = fn;
}

