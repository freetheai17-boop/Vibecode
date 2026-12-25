#include "../../../client.h"

namespace
{
	struct PendingSnapline
	{
		Vector from;
		Vector to;
		ImU32 color;
		float thickness;
	};

	std::deque<PendingSnapline> g_PendingSnaplines;
}

void Snaplines::Clear()
{
	g_PendingSnaplines.clear();
}

void Snaplines::Draw(cl_entity_s* ent)
{
	if (ent && ent->player && Sakura::Player::Local::IsAlive() && cvar.visual_lines && Sakura::Player::IsAlive(ent->index) && Sakura::ScreenShot::IsVisuals())
	{
		if (ent == &g_Player[ent->index].playerHistory || ent == &g_Player[ent->index].playerDeathMark[0] || ent == &g_Player[ent->index].playerDeathMark[1])
			return;

		if (cvar.visual_idhook_only && IdHook::FirstKillPlayer[ent->index] == IDHOOK_PLAYER_OFF)
			return;

		if (!cvar.visual_visual_team && Sakura::Player::SameTeamAsLocal(ent->index))
			return;

		ImRGBA snaplineColor = Sakura::Colors::GetCustomizedTeamColor(ent->index, cvar.visual_lines_color_tt, cvar.visual_lines_color_ct, cvar.rainbow_snaplines_tt, cvar.rainbow_snaplines_ct);

		Vector localOffsets = cvar.visual_chase_cam ? (pmove->origin + pmove->view_ofs + Vector(0, 0, 10)) : pmove->origin;
		Vector enemyOffsets = cvar.visual_chase_cam ? g_Player[ent->index].vEye : ent->origin;

		PendingSnapline line;
		line.from = localOffsets;
		line.to = enemyOffsets;
		line.color = ImColor(snaplineColor.r, snaplineColor.g, snaplineColor.b, snaplineColor.a);
		line.thickness = cvar.visual_lines_thickness > 0.f ? cvar.visual_lines_thickness : 1.f;
		g_PendingSnaplines.push_back(line);
	}
}

void Snaplines::FlushImGui()
{
	if (g_PendingSnaplines.empty())
		return;
	if (!ImGui::GetCurrentContext())
	{
		g_PendingSnaplines.clear();
		return;
	}

	ImDrawList* draw = ImGui::GetCurrentWindow() ? ImGui::GetCurrentWindow()->DrawList : ImGui::GetBackgroundDrawList();
	if (!draw)
	{
		g_PendingSnaplines.clear();
		return;
	}

	for (const PendingSnapline& line : g_PendingSnaplines)
	{
		float a[2] = {}, b[2] = {};
		Vector from = line.from;
		Vector to = line.to;
		if (!WorldToScreen(from, a) || !WorldToScreen(to, b))
			continue;
		draw->AddLine({ IM_ROUND(a[0]), IM_ROUND(a[1]) }, { IM_ROUND(b[0]), IM_ROUND(b[1]) }, line.color, line.thickness);
	}
	g_PendingSnaplines.clear();
}
