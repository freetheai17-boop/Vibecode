#include "client.h"
#include "sakura_mouse.h"

#if !defined(ANDROID) && !defined(__ANDROID__) && !defined(SAKURA_NO_SDL)
#define SAKURA_USE_SDL 1
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>
#else
#define SAKURA_USE_SDL 0
#endif

static bool s_menuOwnsMouse = false;
static bool s_savedRelative = false;
static float s_wheelAccum = 0.f;
static int s_touchX = 0;
static int s_touchY = 0;
static bool s_touchDown = false;

void Sakura_MenuMouse_OnOpen()
{
	if (s_menuOwnsMouse)
		return;

#if SAKURA_USE_SDL
	s_savedRelative = SDL_GetRelativeMouseMode() == SDL_TRUE;
	SDL_SetRelativeMouseMode(SDL_FALSE);
	SDL_ShowCursor(SDL_DISABLE);

	SDL_Window* win = SDL_GetKeyboardFocus();
	if (!win)
		win = SDL_GetMouseFocus();
	if (win)
		SDL_SetWindowGrab(win, SDL_FALSE);

	int w = 0, h = 0;
	if (win)
	{
		SDL_GetWindowSize(win, &w, &h);
		if (w > 0 && h > 0)
			SDL_WarpMouseInWindow(win, w / 2, h / 2);
	}
	else
#endif
	if (g_Engine.pfnSetMousePos && g_Engine.GetWindowCenterX && g_Engine.GetWindowCenterY)
	{
		g_Engine.pfnSetMousePos(g_Engine.GetWindowCenterX(), g_Engine.GetWindowCenterY());
	}

	s_menuOwnsMouse = true;
	s_wheelAccum = 0.f;
}

void Sakura_MenuMouse_OnClose()
{
	if (!s_menuOwnsMouse)
		return;

	s_menuOwnsMouse = false;
	s_wheelAccum = 0.f;

	if (g_Engine.pfnSetMousePos && g_Engine.GetWindowCenterX && g_Engine.GetWindowCenterY)
		g_Engine.pfnSetMousePos(g_Engine.GetWindowCenterX(), g_Engine.GetWindowCenterY());

#if SAKURA_USE_SDL
	SDL_Window* win = SDL_GetKeyboardFocus();
	if (!win)
		win = SDL_GetMouseFocus();
	if (win)
	{
		int w = 0, h = 0;
		SDL_GetWindowSize(win, &w, &h);
		if (w > 0 && h > 0)
			SDL_WarpMouseInWindow(win, w / 2, h / 2);
	}

	SDL_ShowCursor(SDL_DISABLE);
	if (s_savedRelative)
		SDL_SetRelativeMouseMode(SDL_TRUE);
	if (win)
		SDL_SetWindowGrab(win, SDL_TRUE);
#endif
}

void Sakura_MenuMouse_Tick()
{
	if (!s_menuOwnsMouse)
		return;

#if SAKURA_USE_SDL
	if (SDL_GetRelativeMouseMode() == SDL_TRUE)
		SDL_SetRelativeMouseMode(SDL_FALSE);

	SDL_Window* win = SDL_GetKeyboardFocus();
	if (!win)
		win = SDL_GetMouseFocus();
	if (win && SDL_GetWindowGrab(win) == SDL_TRUE)
		SDL_SetWindowGrab(win, SDL_FALSE);

	SDL_ShowCursor(SDL_DISABLE);
#endif
}

void Sakura_MenuMouse_Shutdown()
{
	if (s_menuOwnsMouse)
		Sakura_MenuMouse_OnClose();
}

void Sakura_MenuMouse_GetPos(int* mx, int* my)
{
	int x = 0, y = 0;
#if SAKURA_USE_SDL
	SDL_GetMouseState(&x, &y);
#else
	x = s_touchX;
	y = s_touchY;
	if (g_Engine.GetMousePosition)
	{
		int ex = 0, ey = 0;
		g_Engine.GetMousePosition(&ex, &ey);
		if (ex || ey)
		{
			x = ex;
			y = ey;
			// Keep FeedTouch latch in sync with engine finger→mouse mapping.
			Sakura_MenuMouse_FeedTouch(ex, ey, keysmenu[K_MOUSE1] != 0);
		}
	}
#endif
	if (mx) *mx = x;
	if (my) *my = y;
}

void Sakura_MenuMouse_GetButtons(bool* left, bool* right, bool* middle)
{
#if SAKURA_USE_SDL
	int x = 0, y = 0;
	Uint32 buttons = SDL_GetMouseState(&x, &y);
	if (left) *left = (buttons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
	if (right) *right = (buttons & SDL_BUTTON(SDL_BUTTON_RIGHT)) != 0;
	if (middle) *middle = (buttons & SDL_BUTTON(SDL_BUTTON_MIDDLE)) != 0;
#else
	// Prefer engine mouse1 (SDL finger→mouse on Android) over FeedTouch latch.
	if (left) *left = s_touchDown || keysmenu[K_MOUSE1];
	if (right) *right = keysmenu[K_MOUSE2];
	if (middle) *middle = keysmenu[K_MOUSE3];
#endif
}

float Sakura_MenuMouse_ConsumeWheel()
{
	float w = s_wheelAccum;
	s_wheelAccum = 0.f;

	if (keysmenu[K_MWHEELUP])
		w += 1.f;
	if (keysmenu[K_MWHEELDOWN])
		w -= 1.f;
	return w;
}

void Sakura_MenuMouse_FeedTouch(int x, int y, bool down)
{
	s_touchX = x;
	s_touchY = y;
	s_touchDown = down;
}
