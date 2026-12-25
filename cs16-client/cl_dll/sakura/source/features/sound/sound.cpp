#include "../../client.h"

bool Sakura::Sound::soundInit = false;

void Sakura::Sound::Init()
{
	soundInit = true;
}

void Sakura::Sound::Free()
{
	if (Sakura::Lua::Sounds.size() > 0)
		Sakura::Lua::Sounds.clear();
	soundInit = false;
}

void Sakura::Sound::ReInit()
{
	Free();
	Init();
}
