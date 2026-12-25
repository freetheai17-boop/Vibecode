#include "../client.h"
#include "../fonts/icons.h"
#include "../fonts/weapons.h"
#include "../fonts/font.h"
#include "../internal/sakura_mouse.h"
#include "../compat/sakura_imgui_xash.h"

bool bOldOpenGL = true;
GLint iMajor, iMinor;
bool bInitializeImGui = false;

extern "C" void IN_ActivateMouse(void);
extern "C" void IN_DeactivateMouse(void);

static void Sakura_InitializeImGui()
{
	if (bInitializeImGui)
		return;

	ImGui::CreateContext();
	ImGui_ImplOpenGL2_Init();

	ImGui::StyleColorsDark();
	ImGui::GetStyle().AntiAliasedFill = false;
	ImGui::GetStyle().AntiAliasedLines = false;
	ImGui::GetStyle().FrameRounding = 4.0f;
	ImGui::GetStyle().WindowRounding = 6.0f;
	ImGui::GetStyle().ChildRounding = 6.0f;
	ImGui::GetStyle().PopupRounding = 6.0f;
	ImGui::GetStyle().ScrollbarRounding = 0.0f;
	ImGui::GetStyle().GrabRounding = 0.0f;
	ImGui::GetStyle().FramePadding = ImVec2(4, 3);
	ImGui::GetStyle().WindowPadding = ImVec2(5, 5);
	ImGui::GetStyle().WindowBorderSize = 0.0f;
	ImGui::GetStyle().FrameBorderSize = 0.0f;
	ImGui::GetStyle().PopupBorderSize = 1.0f;
	ImGui::GetStyle().WindowMinSize = ImVec2(10, 10);
	ImGui::GetStyle().ItemSpacing = ImVec2(7, 4);
	ImGui::GetStyle().ItemInnerSpacing = ImVec2(6, 6);
	ImGui::GetStyle().ScrollbarSize = 8.0f;
	ImGui::GetIO().IniFilename = NULL;
	ImGui::GetIO().LogFilename = NULL;

	ImVec4* colors = ImGui::GetStyle().Colors;
	colors[ImGuiCol_ChildBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00);
	colors[ImGuiCol_FrameBg] = ImVec4(0.31f, 0.31f, 0.31f, 0.63f);
	colors[ImGuiCol_Header] = ImVec4(0.33f, 0.33f, 0.33f, 0.39f);
	colors[ImGuiCol_HeaderHovered] = ImVec4(0.97f, 0.19f, 0.98f, 0.80f);
	colors[ImGuiCol_HeaderActive] = ImVec4(0.97f, 0.19f, 0.98f, 1.00f);
	colors[ImGuiCol_PopupBg] = ImVec4(0.11f, 0.12f, 0.14f, 1.00f);

	ImGui::GetIO().Fonts->AddFontDefault();
	ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(Droid_compressed_data, Droid_compressed_size, 12.f, nullptr, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
	Sakura::Menu::Fonts::weaponsFont = ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(compressedWeaponsData, compressedWeaponsSize, 55.f, nullptr, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
	Sakura::Menu::Fonts::icons = ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(compressedIconsData, compressedIconsSize, 22.f, nullptr, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
	Sakura::Menu::Fonts::titleTabFont = ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(Droid_compressed_data, Droid_compressed_size, 14.f, nullptr, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
	Sakura::Menu::Fonts::titleCheatFont = ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(Droid_compressed_data, Droid_compressed_size, 20.f, nullptr, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
	Sakura::Menu::Fonts::defaultFont = ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(Droid_compressed_data, Droid_compressed_size, 12.f, nullptr, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
	ImGui::GetIO().Fonts->Build();

	if (cvar.gui_key < 0 || cvar.gui_key > 254)
		cvar.gui_key = K_F11;

	bInitializeImGui = true;
}

static void Sakura_FeedImGuiInput()
{
	ImGuiIO& io = ImGui::GetIO();

	SCREENINFO screen;
	memset(&screen, 0, sizeof(screen));
	screen.iSize = sizeof(SCREENINFO);
	if (g_Engine.pfnGetScreenInfo)
		g_Engine.pfnGetScreenInfo(&screen);

	float dw = (float)screen.iWidth;
	float dh = (float)screen.iHeight;
	// Prefer engine screen size for ImGui layout/mouse. Only fall back to the
	// GL viewport when screen info is missing — mixing a letterboxed viewport
	// with full-screen mouse coords shears scissor rects into tiled garbage.
	GLint vp[4] = { 0, 0, 0, 0 };
	glGetIntegerv(GL_VIEWPORT, vp);
	if (dw <= 0.f || dh <= 0.f)
	{
		if (vp[2] > 0 && vp[3] > 0)
		{
			dw = (float)vp[2];
			dh = (float)vp[3];
		}
	}
	if (dw > 0.f && dh > 0.f)
		io.DisplaySize = ImVec2(dw, dh);
	io.DisplayFramebufferScale = ImVec2(1.f, 1.f);

#if defined(ANDROID) || defined(__ANDROID__)
	// Always feed pointer so the floating Sakura toggle is clickable with menu closed.
	const bool uiMouse = true;
#else
	const bool uiMouse = bShowMenu || popoup;
#endif
	int mx = 0, my = 0;
	if (uiMouse)
		Sakura_MenuMouse_GetPos(&mx, &my);
	else if (g_Engine.GetMousePosition)
		g_Engine.GetMousePosition(&mx, &my);
	io.MousePos = ImVec2((float)mx, (float)my);

	bool left = false, right = false, middle = false;
	if (uiMouse)
	{
		Sakura_MenuMouse_GetButtons(&left, &right, &middle);
		// Merge engine key events so brief clicks are not missed.
		left = left || keysmenu[K_MOUSE1];
		right = right || keysmenu[K_MOUSE2];
		middle = middle || keysmenu[K_MOUSE3];
	}
	else
	{
		left = keysmenu[K_MOUSE1];
		right = keysmenu[K_MOUSE2];
		middle = keysmenu[K_MOUSE3];
	}

	io.MouseDown[0] = left;
	io.MouseDown[1] = right;
	io.MouseDown[2] = middle;
	io.MouseWheel = Sakura_MenuMouse_ConsumeWheel();

	io.KeyCtrl = keysmenu[K_CTRL];
	io.KeyShift = keysmenu[K_SHIFT];
	io.KeyAlt = keysmenu[K_ALT];

	// Software cursor every frame while the menu (or startup popup) is up.
	io.MouseDrawCursor = bShowMenu || popoup;
}

static bool Sakura_UiWantsMouse()
{
	return bShowMenu || popoup;
}

bool checkdrawscreen()
{
	bool checkdrawhud = Sakura::ScreenShot::IsDrawing();
	static bool drawhud = checkdrawhud;
	if (drawhud != checkdrawhud)
	{
		drawhud = checkdrawhud;
		return true;
	}
	return false;
}

bool checkmenu()
{
	// Start as "UI closed" so the first frame with the startup popup (or menu)
	// is treated as a rising edge and actually captures the mouse.
	static bool checkmenu = false;
	const bool wants = Sakura_UiWantsMouse();
	if (checkmenu != wants)
	{
		checkmenu = wants;
		return true;
	}
	return false;
}

void MenuHandle()
{
	if (checkdrawscreen())
	{
		if (Sakura_UiWantsMouse())
		{
			if (Sakura::ScreenShot::IsDrawing())
			{
				ImGui::GetIO().MouseDrawCursor = true;
				if (bShowMenu)
					changewindowfocus = true;
			}
			else
				ImGui::GetIO().MouseDrawCursor = false;
		}
	}

	if (checkmenu())
	{
		if (Sakura_UiWantsMouse())
		{
			ImGui::GetIO().MouseDrawCursor = true;
			IN_DeactivateMouse();
			Sakura_MenuMouse_OnOpen();
			if (bShowMenu)
				changewindowfocus = true;
		}
		else
		{
			ImGui::GetIO().MouseDrawCursor = false;
			Sakura_MenuMouse_OnClose();
			IN_ActivateMouse();
		}
	}

	if (Sakura_UiWantsMouse())
		Sakura_MenuMouse_Tick();
}

void ClearHudKeys()
{
	// Keep modifier/mouse held state alive for ImGui; one-shot keys are cleared.
	static const int sticky[] = {
		K_CTRL, K_SHIFT, K_ALT,
		K_MOUSE1, K_MOUSE2, K_MOUSE3, K_MOUSE4, K_MOUSE5,
		K_MWHEELUP, K_MWHEELDOWN
	};

	for (size_t i = 0; i < 256; ++i)
	{
		if (!keysmenu[i])
			continue;

		bool keep = false;
		for (int s : sticky)
		{
			if ((int)i == s)
			{
				keep = true;
				break;
			}
		}
		if (!keep)
			keysmenu[i] = false;
	}

	// Wheel is edge-triggered — consume after feeding ImGui.
	keysmenu[K_MWHEELUP] = false;
	keysmenu[K_MWHEELDOWN] = false;
}

void ClearSound()
{
	if (Sound_No_Index.size() && GetTickCount() - Sound_No_Index.front().timestamp > 900)
		Sound_No_Index.pop_front();

	if (Sound_Index.size() && GetTickCount() - Sound_Index.front().timestamp > 900)
		Sound_Index.pop_front();
}

#if defined(ANDROID) || defined(__ANDROID__)
// Engine HUD toggle — no ImGui, so opening the menu does not require a raw GLES
// pass that can desync Xash and leave "Sakura" tiles / hall-of-mirrors.
static void Sakura_AndroidHudToggle()
{
	SCREENINFO screen;
	memset(&screen, 0, sizeof(screen));
	screen.iSize = sizeof(SCREENINFO);
	if (g_Engine.pfnGetScreenInfo)
		g_Engine.pfnGetScreenInfo(&screen);
	if (screen.iWidth <= 0 || screen.iHeight <= 0)
		return;

	const int pad = 12;
	const int bw = 96;
	const int bh = 40;
	const int x = screen.iWidth - bw - pad;
	const int y = pad;

	if (g_Engine.pfnFillRGBA)
		g_Engine.pfnFillRGBA(x, y, bw, bh, 30, 90, 180, 160);
	if (g_Engine.pfnDrawSetTextColor)
		g_Engine.pfnDrawSetTextColor(1.f, 1.f, 1.f);
	if (g_Engine.pfnDrawConsoleString)
		g_Engine.pfnDrawConsoleString(x + 18, y + 12, bShowMenu ? (char*)"Close" : (char*)"Sakura");

	// Rising-edge hit test (touch / mouse).
	static bool s_wasDown = false;
	int mx = 0, my = 0;
	bool left = false, right = false, middle = false;
	Sakura_MenuMouse_GetPos(&mx, &my);
	Sakura_MenuMouse_GetButtons(&left, &right, &middle);
	left = left || keysmenu[K_MOUSE1];
	const bool down = left;
	const bool inBtn = mx >= x && mx <= x + bw && my >= y && my <= y + bh;
	if (down && !s_wasDown && inBtn)
	{
		bShowMenu = !bShowMenu;
		if (bShowMenu)
			Sakura_MenuMouse_OnOpen();
		else
			Sakura_MenuMouse_OnClose();
	}
	s_wasDown = down;
}
#endif

void Sakura_RenderMenu()
{
	ColorChange();
	ClearSound();

#if defined(ANDROID) || defined(__ANDROID__)
	// Draw the safe HUD toggle every frame (no ImGui involvement).
	Sakura_AndroidHudToggle();

	// Load GL from the ACTIVE renderer (GL4ES/gles1), never libGLESv1_CM.
	Sakura_Xash_BindGLDispatch();
	if (!Sakura_GLES_IsReady())
	{
		ClearHudKeys();
		return;
	}
#endif

	const bool drawVisuals = Sakura::ScreenShot::IsVisuals();
#if defined(ANDROID) || defined(__ANDROID__)
	// visual_android_imgui (default 1): always-on overlays with GLES scrub.
	// Set to 0 to fall back to menu-only if a device still tiles.
	const bool androidOverlays = cvar.visual_android_imgui != 0.f;
	const bool needImGui = bShowMenu || popoup || (androidOverlays && drawVisuals);
#else
	const bool needImGui = bShowMenu || popoup || drawVisuals;
#endif
	if (!needImGui)
	{
		ClearHudKeys();
		return;
	}

	Sakura_InitializeImGui();

	// Apply mouse ownership before feeding ImGui so the first open frame is correct.
	MenuHandle();
	Sakura_FeedImGuiInput();

	ImGui_ImplOpenGL2_NewFrame();
	ImGui::NewFrame();

#if defined(ANDROID) || defined(__ANDROID__)
	const bool drawOverlays = androidOverlays && drawVisuals;
#else
	const bool drawOverlays = drawVisuals;
#endif

	if (drawOverlays)
	{
		DrawFullScreenWindow();
		DrawOverview();
		DrawKzWindows();

		for (size_t i = 0; i < Sakura::Lua::scripts.size(); ++i)
		{
			auto& script = Sakura::Lua::scripts[i];

			if (!script.HasCallback(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_RENDERING_WINDOW))
				continue;

			auto& callbacks = script.GetCallbacks(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_RENDERING_WINDOW);
			for (const auto& callback : callbacks)
			{
				try
				{
					callback();
				}
				catch (luabridge::LuaException const& error)
				{
					if (script.GetState())
					{
						Sakura::Lua::Error("Error has occured in the lua \"On Window Render\" script: %s", error.what());
						script.RemoveAllCallbacks();
					}
				}
			}
		}
	}

	if (drawOverlays || bShowMenu)
		DrawMenuWindow();

	DrawPopupWindow();

	ImGui::Render();
	ImDrawData* drawData = ImGui::GetDrawData();
	if (drawData && drawData->CmdListsCount > 0 && drawData->TotalVtxCount > 0)
	{
		Sakura_Xash_PrepareGLForImGui();
		ImGui_ImplOpenGL2_RenderDrawData(drawData);
		Sakura_Xash_InvalidateGLAfterImGui();
	}

	ClearHudKeys();
}
