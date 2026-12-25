#include "client.h"

PlayerInfoLocal g_Local;
PlayerInfo g_Player[33];

extern "C" void Sakura_ApplyHudPlayer(int id, int team, int vip, int dead, int health)
{
	if (id < 1 || id > 32)
		return;
	if (team == TEAM_TT || team == TEAM_CT)
		g_Player[id].iTeam = team;
	g_Player[id].bVip = vip != 0;
	g_Player[id].bAliveInScoreTab = !dead;
	if (health > 0)
		g_Player[id].iHealth = health;
}

extern "C" void Sakura_ApplyLocalTeam(int team)
{
	if (team == TEAM_TT || team == TEAM_CT)
		g_Local.iTeam = team;
}

bool Sakura::Player::SameTeam(const int indexA, const int indexB)
{
	if (indexA < 1 || indexA > 32 || indexB < 1 || indexB > 32)
		return false;
	const int teamA = g_Player[indexA].iTeam;
	const int teamB = g_Player[indexB].iTeam;
	if (teamA != TEAM_TT && teamA != TEAM_CT)
		return false;
	if (teamB != TEAM_TT && teamB != TEAM_CT)
		return false;
	return teamA == teamB;
}

bool Sakura::Player::SameTeamAsLocal(const int index)
{
	if (index < 1 || index > 32)
		return false;
	const int other = g_Player[index].iTeam;
	const int local = g_Local.iTeam;
	if (other != TEAM_TT && other != TEAM_CT)
		return false;
	if (local != TEAM_TT && local != TEAM_CT)
		return false;
	return other == local;
}

bool Sakura::Player::IsAlive(const int index)
{
	if (!pmove || index < 1 || index > 32)
		return false;
	if (index == pmove->player_index + 1)
		return false;
	if (pmove->iuser1 == OBS_IN_EYE && pmove->iuser2 == index)
		return false;

	// Prefer scoretab / HUD sync.
	if (g_Player[index].bAliveInScoreTab)
		return true;

	// Xash ScoreAttrib/TeamInfo can lag; health from HUD or a live entity is enough.
	if (g_Player[index].iHealth > 0)
		return true;

	cl_entity_s* ent = g_Engine.GetEntityByIndex(index);
	if (ent && ent->player && !(ent->curstate.effects & EF_NODRAW))
	{
		cl_entity_s* local = g_Engine.GetLocalPlayer();
		if (local && ent->curstate.messagenum >= (local->curstate.messagenum - 64))
			return true;
	}

	return false;
}

bool Sakura::Player::Local::IsAlive()
{
	if (pmove == nullptr) return false; // fixing crash on inject
	cl_entity_s* ent = g_Engine.GetEntityByIndex(pmove->player_index + 1);
	// Do not require iTeam != 0: TeamInfo can lag behind on Xash/Android and
	// that used to disable every HNS/Misc CreateMove feature.
	if (ent &&
		ent->player &&
		ent->curstate.iuser1 == OBS_NONE &&
		pmove->view_ofs[2] != PM_DEAD_VIEWHEIGHT &&
		g_Local.iPrevHealth > 0)
		return true;

	return false;
}

bool Sakura::Player::Local::InGame()
{
	char* szMap = (char*)g_Engine.pfnGetLevelName();
	return (szMap && szMap[0]);
}

void Sakura::Player::Local::Update(const float frametime, const usercmd_s* cmd)
{
	Vector localPlayerOrigin = pmove->origin;
	localPlayerOrigin[2] -= 8192;

	pmtrace_t* trace = g_Engine.PM_TraceLine(pmove->origin, localPlayerOrigin, 1, (pmove->flags & FL_DUCKING) ? 1 : 0, -1);

	g_Local.ViewModel = g_Engine.GetViewModel();
	g_Local.flHeightorigin = abs(trace->endpos.z - pmove->origin.z);
	g_Local.flGroundangle = acos(trace->plane.normal[2]) / M_PI * 180;
	g_Local.m_flFrameTime = frametime;
	g_Local.sLerpMSec = cmd->lerp_msec;
}

void Sakura::Player::Local::RunCommands()
{
	static bool run = true;
	if (run)
	{
		g_Engine.pfnClientCmd("setinfo revemu 1"); // for steam id changer, some server kicks if doesn't have it
		g_Engine.pfnClientCmd("cl_showfps 1");
		run = false;
	}
}

unsigned int Cstrike_SequenceInfo[] =
{
	0,	0,	0,	0,	0,	0,	0,	0,	0,	0, // 0..9   
	0,	1,	2,	0,	1,	2,	0,	1,	2,	0, // 10..19 
	1,	2,	0,	1,	1,	2,	0,	1,	1,	2, // 20..29 
	0,	1,	2,	0,	1,	2,	0,	1,	2,	0, // 30..39 
	1,	2,	0,	1,	2,	0,	1,	2,	0,	1, // 40..49 
	2,	0,	1,	2,	0,	0,	0,	8,	0,	8, // 50..59 
	0, 16,	0, 16,	0,	0,	1,	1,	2,	0, // 60..69 
	1,	1,	2,	0,	1,	0,	1,	0,	1,	2, // 70..79 
	0,	1,	2, 	32, 40, 32, 40, 32, 32, 32, // 80..89
	33, 64, 33, 34, 64, 65, 34, 32, 32, 4, // 90..99
	4,	4,	4,	4,	4,	4,	4,	4,	4,	4, // 100..109
	4                                      	// 110
};