#pragma once

// Bind Sakura GL entry points to the engine's active renderer (GL4ES/gles*).
void Sakura_Xash_BindGLDispatch();
// Prepare Xash/GLES state so ImGui OpenGL2 (client arrays + raw binds) is safe.
void Sakura_Xash_PrepareGLForImGui();
// Re-sync Xash GL state after ImGui OpenGL2 (raw GLES) rendering.
void Sakura_Xash_InvalidateGLAfterImGui();
