#include "client.h"
#include "sakura_mouse.h"

bool Sakura::Unloading = false;
char Sakura::CheatDir[MAX_PATH];
char Sakura::HLDir[MAX_PATH];
HINSTANCE Sakura::Module = nullptr;

playermove_t* sakura_pmove = nullptr;
bool sakura_sendpacket = true;
bool sakura_initialized = false;

static client_state_t g_sakura_client_state;
static client_static_t g_sakura_client_static;

static void Sakura_CopyDir(char* dst, size_t dstsz, const char* src)
{
	if (!dst || dstsz == 0)
		return;
	dst[0] = 0;
	if (!src)
		return;
	strncpy(dst, src, dstsz - 1);
	dst[dstsz - 1] = 0;
	Sakura_NormalizeSlashes(dst);
	size_t len = strlen(dst);
	if (len > 0 && dst[len - 1] != '/' && len + 1 < dstsz)
	{
		dst[len] = '/';
		dst[len + 1] = 0;
	}
}

float Sakura_ClientTimeMs()
{
	if (g_Engine.GetClientTime)
		return g_Engine.GetClientTime() * 1000.0f;
	if (gEngfuncs.GetClientTime)
		return gEngfuncs.GetClientTime() * 1000.0f;
	return 0.0f;
}

void Sakura_UpdateEngineStubs()
{
	g_sakura_client_state.time = Sakura_ClientTimeMs() / 1000.0;
	g_sakura_client_state.oldtime = g_sakura_client_state.time;
	g_sakura_client_state.validsequence = (g_sakura_client_state.validsequence + 1) & (SAKURA_CMD_BACKUP - 1);
	if (g_sakura_client_state.validsequence == 0)
		g_sakura_client_state.validsequence = 1;

	const char* level = nullptr;
	if (g_Engine.pfnGetLevelName)
		level = g_Engine.pfnGetLevelName();
	if (level)
	{
		strncpy(g_sakura_client_state.levelname, level, sizeof(g_sakura_client_state.levelname) - 1);
		g_sakura_client_state.levelname[sizeof(g_sakura_client_state.levelname) - 1] = 0;
	}

	client_state = &g_sakura_client_state;
	client_static = &g_sakura_client_static;
	g_pNetchan = &g_sakura_client_static.netchan;
}

void Sakura::Unload()
{
	Sakura_Shutdown();
}

static void Sakura_Cmd_ToggleMenu(void)
{
	bShowMenu = !bShowMenu;
	if (bShowMenu)
		Sakura_MenuMouse_OnOpen();
	else
	{
		Sakura_MenuMouse_OnClose();
		if (cvar.misc_auto_config_save)
			SaveCvar();
	}
}

void Sakura_Init()
{
	if (sakura_initialized)
		return;

	srand((unsigned)time(nullptr));

	g_Engine = gEngfuncs;
	g_pEngine = &g_Engine;

	Sakura_EngineStubs_Init();
	Sakura_UpdateEngineStubs();

	const char* gameDir = "cstrike";
	if (g_Engine.pfnGetGameDirectory)
		gameDir = g_Engine.pfnGetGameDirectory();

	Sakura_CopyDir(Sakura::HLDir, sizeof(Sakura::HLDir), gameDir);

	char cheatDir[MAX_PATH];
	snprintf(cheatDir, sizeof(cheatDir), "%ssakura/", Sakura::HLDir);
	Sakura_CopyDir(Sakura::CheatDir, sizeof(Sakura::CheatDir), cheatDir);

	Sakura::File::Init();
	Sakura::Config::GetDefault();
	Sakura::Config::GetAll();
	LoadCvar();

	// Menu opens on F11 (user request); mid-session rebind via the menu still works.
	cvar.gui_key = K_F11;

	if (g_Engine.pfnAddCommand)
		g_Engine.pfnAddCommand("sakura_menu", Sakura_Cmd_ToggleMenu);
	// Engine-side binds survive Android keyboards that never deliver F11 to HUD_Key_Event.
	if (g_Engine.pfnClientCmd)
		g_Engine.pfnClientCmd("bind \"F11\" \"sakura_menu\"; bind \"INS\" \"sakura_menu\"; bind \"F10\" \"sakura_menu\"");

	Sakura::Message::User::Hook();
	Sakura::Hands::InitTextures();
	Sakura::Hitboxes::InitPlayerModels();
	Sakura::Lua::Reload();
	Sakura::Sound::Init();

	// Studio hooks install from Sakura_OnHUD_GetStudioModelInterface once
	// the host hands us the live engine_studio_api / r_studio_interface tables.
	Sakura_HookEventSound();
	Sakura_HookHudDraw();

	sakura_initialized = true;
	Sakura::Log::File("Sakura internal module initialized");
}

void Sakura_VidInit()
{
	Sakura_UpdateEngineStubs();
}

void Sakura_Shutdown()
{
	if (!sakura_initialized && !bInitializeImGui)
		return;

	bShowMenu = false;
	Sakura_MenuMouse_Shutdown();
	Sakura::Message::User::UnHook();
	Sakura::Sound::Free();
	Sakura::Lua::Close();

	if (bInitializeImGui)
	{
		ImGui_ImplOpenGL2_Shutdown();
		ImGui::DestroyContext();
		bInitializeImGui = false;
	}

	sakura_initialized = false;
	Sakura::Log::File("Sakura internal module shut down");
}

static double sakura_speed_scale = 1.0;

void bSendpacket(bool status)
{
	// Xash resolves Sakura_CL_SendPacket and holds back packets when false.
	sakura_sendpacket = status;
}

void AdjustSpeed(double speed)
{
	if (speed <= 0.0)
		speed = 1.0;
	sakura_speed_scale = speed;
}

double Sakura_GetSpeedScale(void)
{
	return sakura_speed_scale;
}
