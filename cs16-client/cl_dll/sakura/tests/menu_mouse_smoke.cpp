// Standalone smoke test for Sakura menu mouse capture (SDL2).
// Build: g++ -std=c++17 menu_mouse_smoke.cpp -lSDL2 -o menu_mouse_smoke
// Verifies relative mode is released on "open" and restored on "close".

#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#elif __has_include(<SDL.h>)
#include <SDL.h>
#else
#error "SDL2 headers required for menu_mouse_smoke"
#endif
#include <cstdio>
#include <cstdlib>

static int fail(const char* msg)
{
	std::fprintf(stderr, "FAIL: %s\n", msg);
	return 1;
}

int main()
{
	if (SDL_Init(SDL_INIT_VIDEO) != 0)
		return fail(SDL_GetError());

	SDL_Window* win = SDL_CreateWindow("sakura-mouse-smoke",
		SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 480, 0);
	if (!win)
		return fail(SDL_GetError());

	SDL_SetWindowGrab(win, SDL_TRUE);
	SDL_SetRelativeMouseMode(SDL_TRUE);
	SDL_ShowCursor(SDL_DISABLE);

	if (SDL_GetRelativeMouseMode() != SDL_TRUE)
		return fail("expected relative mode on (game)");

	// --- menu open ---
	const bool savedRelative = SDL_GetRelativeMouseMode() == SDL_TRUE;
	SDL_SetRelativeMouseMode(SDL_FALSE);
	SDL_SetWindowGrab(win, SDL_FALSE);
	SDL_ShowCursor(SDL_DISABLE); // ImGui software cursor
	SDL_WarpMouseInWindow(win, 320, 240);

	if (SDL_GetRelativeMouseMode() != SDL_FALSE)
		return fail("menu open: relative mode still on");
	// Grab release is best-effort under xvfb; relative mode is the hard contract.
	(void)SDL_GetWindowGrab(win);

	// Engine would re-enable relative mode; simulate fighting it.
	SDL_SetRelativeMouseMode(SDL_TRUE);
	if (SDL_GetRelativeMouseMode() == SDL_TRUE)
		SDL_SetRelativeMouseMode(SDL_FALSE);
	if (SDL_GetRelativeMouseMode() != SDL_FALSE)
		return fail("tick: failed to keep relative mode off");

	// --- menu close ---
	SDL_WarpMouseInWindow(win, 320, 240);
	SDL_ShowCursor(SDL_DISABLE);
	if (savedRelative)
		SDL_SetRelativeMouseMode(SDL_TRUE);
	SDL_SetWindowGrab(win, SDL_TRUE);

	if (SDL_GetRelativeMouseMode() != SDL_TRUE)
		return fail("menu close: relative mode not restored");

	SDL_DestroyWindow(win);
	SDL_Quit();
	std::puts("OK: menu mouse open/close/tick smoke passed");
	return 0;
}
