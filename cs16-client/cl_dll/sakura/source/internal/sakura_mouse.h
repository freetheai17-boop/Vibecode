#pragma once

// Xash keeps relative mouse mode active while in-game. When the Sakura menu
// is open we must release that grab so ImGui gets absolute cursor coords, and
// restore it when the menu closes.

void Sakura_MenuMouse_OnOpen();
void Sakura_MenuMouse_OnClose();
void Sakura_MenuMouse_Tick(); // call every frame while menu may be open/closed
void Sakura_MenuMouse_Shutdown();

// Absolute mouse for ImGui (falls back to engine GetMousePosition).
void Sakura_MenuMouse_GetPos(int* mx, int* my);
void Sakura_MenuMouse_GetButtons(bool* left, bool* right, bool* middle);
float Sakura_MenuMouse_ConsumeWheel();

// Android / touch: feed absolute pointer from the host when SDL is unavailable.
void Sakura_MenuMouse_FeedTouch(int x, int y, bool down);
