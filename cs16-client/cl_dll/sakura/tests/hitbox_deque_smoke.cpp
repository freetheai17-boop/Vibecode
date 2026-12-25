// Compile/run smoke: playeresp hitbox deque fill + screen-box out struct.
// g++ -std=c++17 hitbox_deque_smoke.cpp -o /tmp/hitbox_deque_smoke && /tmp/hitbox_deque_smoke

#include <cstdio>
#include <deque>
#include <cstring>

struct Vec3 { float x, y, z; };
struct EspHitbox { Vec3 HitboxMulti[8]; };
struct PlayerEsp
{
	int index;
	int sequence;
	Vec3 origin;
	std::deque<EspHitbox> PlayerEspHitbox;
};
struct EspScreenBox { float x, y, w, h, xo, yo; };

static void FillMock(PlayerEsp& esp)
{
	esp.index = 2;
	esp.sequence = 0;
	esp.origin = { 100.f, 200.f, 50.f };
	EspHitbox hb = {};
	for (int i = 0; i < 8; ++i)
		hb.HitboxMulti[i] = { esp.origin.x + i, esp.origin.y, esp.origin.z };
	esp.PlayerEspHitbox.push_back(hb);
}

static bool CalcScreenMock(const PlayerEsp& esp, EspScreenBox& out)
{
	if (esp.PlayerEspHitbox.empty())
		return false;
	out.xo = esp.origin.x;
	out.yo = esp.origin.y;
	out.x = esp.origin.x - 10.f;
	out.y = esp.origin.y - 20.f;
	out.w = 20.f;
	out.h = 40.f;
	return true;
}

int main()
{
	std::deque<PlayerEsp> PlayerEspList;
	PlayerEsp e;
	FillMock(e);
	PlayerEspList.push_back(e);

	if (PlayerEspList.size() != 1 || PlayerEspList[0].PlayerEspHitbox.size() != 1)
	{
		std::puts("FAIL: deque fill");
		return 1;
	}
	EspScreenBox box = {};
	if (!CalcScreenMock(PlayerEspList[0], box) || box.w <= 0.f)
	{
		std::puts("FAIL: screen box");
		return 1;
	}
	PlayerEspList.clear();
	if (!PlayerEspList.empty())
	{
		std::puts("FAIL: clear");
		return 1;
	}
	std::puts("OK: hitbox deque smoke");
	return 0;
}
