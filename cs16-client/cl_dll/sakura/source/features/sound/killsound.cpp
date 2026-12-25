#include "../../client.h"

DWORD Sakura::Sound::MonsterKill;
DWORD Sakura::Sound::TripleKill;
DWORD Sakura::Sound::DoubleKill;
DWORD Sakura::Sound::Headshot;

DWORD Sakura::Sound::dkTimer = 0;
DWORD Sakura::Sound::tkTimer = 0;
DWORD Sakura::Sound::mkTimer = 0;

void Sakura::Sound::KillSound(const int headshot)
{
	(void)headshot;
	if (!cvar.radio_kill_sound)
		return;
}
