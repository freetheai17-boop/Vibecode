#include "../../client.h"

int Sakura::ScreenShot::Type = -1;
int Sakura::ScreenShot::SkippedFrames = 0;
bool Sakura::ScreenShot::DrawVisuals = true;
bool Sakura::ScreenShot::CanMakeScreen = true;

bool Sakura::ScreenShot::IsDrawing()
{
	return DrawVisuals && (!cvar.route_auto || cvar.route_draw_visual);
}

bool Sakura::ScreenShot::IsVisuals()
{
	// Screenshot/snapshot engine hooks are unavailable internally, so visuals
	// stay enabled unless a route is hiding them.
	return DrawVisuals && (!cvar.route_auto || cvar.route_draw_visual);
}

void Sakura::ScreenShot::Run()
{
	DrawVisuals = true;
	CanMakeScreen = true;
	SkippedFrames = 0;
}

void Sakura::ScreenShot::Snapshot()
{
}

void Sakura::ScreenShot::Screenshot()
{
}
