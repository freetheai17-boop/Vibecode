// Mirrors CreateMove bSendpacket(true) reset so fakelag cannot stick false.
#include <cstdio>

static bool sakura_sendpacket = true;

static void bSendpacket(bool status)
{
	sakura_sendpacket = status;
}

static void FakeCreateMove_WithFakelag()
{
	// CRITICAL reset at start of CreateMove
	bSendpacket(true);

	// Feature requests a one-frame choke
	bSendpacket(false);
}

static void FakeCreateMove_Idle()
{
	bSendpacket(true);
}

int main()
{
	FakeCreateMove_WithFakelag();
	if (sakura_sendpacket)
	{
		std::puts("FAIL: expected choke during fakelag frame");
		return 1;
	}
	FakeCreateMove_Idle();
	if (!sakura_sendpacket)
	{
		std::puts("FAIL: sendpacket stuck false after next CreateMove");
		return 1;
	}
	std::puts("OK: sendpacket reset smoke");
	return 0;
}
