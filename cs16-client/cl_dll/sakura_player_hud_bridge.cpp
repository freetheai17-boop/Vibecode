// Bridge stock HUD player/team tables into Sakura g_Player[].
#include "hud.h"
#include "cl_util.h"
#include "cdll_dll.h" // TEAM_TERRORIST / TEAM_CT

// Implemented in sakura (player.cpp) — keep ABI as plain C ints.
extern "C" void Sakura_ApplyHudPlayer(int id, int team, int vip, int dead, int health);
extern "C" void Sakura_ApplyLocalTeam(int team);

void Sakura_SyncPlayersFromHud()
{
	const int maxClients = gEngfuncs.GetMaxClients();
	for (int i = 1; i <= maxClients && i <= MAX_PLAYERS; ++i)
	{
		const extra_player_info_t& extra = g_PlayerExtraInfo[i];

		int team = 0;
		if (extra.teamnumber == TEAM_TERRORIST)
			team = 1; // TEAM_TT
		else if (extra.teamnumber == TEAM_CT)
			team = 2; // TEAM_CT
		else if (extra.teamname[0])
		{
			if (!stricmp(extra.teamname, "TERRORIST") || !stricmp(extra.teamname, "TE"))
				team = 1;
			else if (!stricmp(extra.teamname, "CT"))
				team = 2;
		}

		int health = 0;
		if (extra.health > 0)
			health = extra.health;
		else if (extra.sb_health > 0)
			health = extra.sb_health;

		Sakura_ApplyHudPlayer(i, team, extra.vip ? 1 : 0, extra.dead ? 1 : 0, health);
	}

	cl_entity_t* local = gEngfuncs.GetLocalPlayer();
	if (local)
	{
		const int idx = local->index;
		if (idx >= 1 && idx <= MAX_PLAYERS)
		{
			const extra_player_info_t& extra = g_PlayerExtraInfo[idx];
			int team = 0;
			if (extra.teamnumber == TEAM_TERRORIST)
				team = 1;
			else if (extra.teamnumber == TEAM_CT)
				team = 2;
			if (team != 0)
				Sakura_ApplyLocalTeam(team);
		}
	}
}
