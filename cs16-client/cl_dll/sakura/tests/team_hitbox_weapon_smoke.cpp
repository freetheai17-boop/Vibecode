// Standalone smoke: SameTeam rules, hitbox studio-id resolve, weapon IDs.
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <cstring>
#include <cmath>

enum { TEAM_TT = 1, TEAM_CT = 2 };

struct FakePlayer { int iTeam; };
static FakePlayer g_Player[33];
static FakePlayer g_Local;

static bool SameTeamAsLocal(int index)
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

struct playeraimhitbox_t {
	int StudioId;
	float HitboxFOV;
};

struct playeraim_t {
	int index;
	std::deque<playeraimhitbox_t> PlayerAimHitbox;
};

static int ResolveHitboxIndex(const playeraim_t& Aim, int studioHitboxId)
{
	if (Aim.PlayerAimHitbox.empty())
		return -1;
	for (size_t i = 0; i < Aim.PlayerAimHitbox.size(); ++i)
	{
		if (Aim.PlayerAimHitbox[i].StudioId == studioHitboxId)
			return static_cast<int>(i);
	}
	for (size_t i = 0; i < Aim.PlayerAimHitbox.size(); ++i)
	{
		if (Aim.PlayerAimHitbox[i].StudioId == 11) // HITBOX_HEAD
			return static_cast<int>(i);
	}
	return 0;
}

enum {
	WEAPON_GLOCK18 = 17,
	WEAPON_MP5N = 19,
	WEAPON_AK47 = 28
};

int main()
{
	// Team 0 must never match.
	g_Local.iTeam = 0;
	g_Player[2].iTeam = 0;
	if (SameTeamAsLocal(2))
	{
		std::puts("FAIL: team 0==0 treated as teammates");
		return 1;
	}
	g_Local.iTeam = TEAM_TT;
	g_Player[2].iTeam = 0;
	if (SameTeamAsLocal(2))
	{
		std::puts("FAIL: unassigned enemy treated as teammate");
		return 1;
	}
	g_Player[2].iTeam = TEAM_TT;
	if (!SameTeamAsLocal(2))
	{
		std::puts("FAIL: real teammates not detected");
		return 1;
	}
	g_Player[3].iTeam = TEAM_CT;
	if (SameTeamAsLocal(3))
	{
		std::puts("FAIL: enemy treated as teammate");
		return 1;
	}

	// Filtered deque: studio ids 0,1,11 after dropping shield boxes.
	playeraim_t Aim;
	Aim.index = 2;
	Aim.PlayerAimHitbox.push_back({0, 1.f});
	Aim.PlayerAimHitbox.push_back({1, 2.f});
	Aim.PlayerAimHitbox.push_back({11, 0.5f});
	if (ResolveHitboxIndex(Aim, 11) != 2)
	{
		std::puts("FAIL: head studio 11 should map to deque index 2");
		return 1;
	}
	if (ResolveHitboxIndex(Aim, 99) != 2)
	{
		std::puts("FAIL: missing studio id should fall back to head");
		return 1;
	}
	playeraim_t Empty;
	if (ResolveHitboxIndex(Empty, 11) != -1)
	{
		std::puts("FAIL: empty aim should return -1");
		return 1;
	}

	if (WEAPON_GLOCK18 != 17 || WEAPON_MP5N != 19 || WEAPON_AK47 != 28)
	{
		std::puts("FAIL: weapon id constants");
		return 1;
	}

	std::puts("OK: team/hitbox/weapon smoke");
	return 0;
}
