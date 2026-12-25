// Compile smoke: usermsg previous-handler capture pattern used by Sakura_Init.
// g++ -std=c++17 -c usermsg_chain_smoke.cpp -o /tmp/usermsg_chain_smoke.o

#include <cstdio>
#include <cstring>

typedef int (*UserMsgFn)(const char* name, int size, void* buf);

static UserMsgFn g_prevDeathMsg = nullptr;
static int g_stockCalls = 0;
static int g_sakuraCalls = 0;

static int Stock_DeathMsg(const char* name, int size, void* buf)
{
	(void)name; (void)size; (void)buf;
	++g_stockCalls;
	return 1;
}

static int Sakura_DeathMsg(const char* name, int size, void* buf)
{
	++g_sakuraCalls;
	if (g_prevDeathMsg)
		return g_prevDeathMsg(name, size, buf);
	return 0;
}

// Host helper mirrors Sakura_HookUserMsg capture-before-replace.
static UserMsgFn HookUserMsg(const char* name, UserMsgFn next, UserMsgFn* prevOut)
{
	(void)name;
	*prevOut = Stock_DeathMsg; // existing HUD handler
	return next;
}

int main()
{
	UserMsgFn installed = HookUserMsg("DeathMsg", Sakura_DeathMsg, &g_prevDeathMsg);
	if (installed != Sakura_DeathMsg || g_prevDeathMsg != Stock_DeathMsg)
	{
		std::puts("FAIL: hook capture");
		return 1;
	}
	char buf[8] = {};
	installed("DeathMsg", 0, buf);
	if (g_sakuraCalls != 1 || g_stockCalls != 1)
	{
		std::printf("FAIL: chain calls sakura=%d stock=%d\n", g_sakuraCalls, g_stockCalls);
		return 1;
	}
	std::puts("OK: usermsg chain smoke");
	return 0;
}
