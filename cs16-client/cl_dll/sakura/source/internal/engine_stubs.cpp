#include "client.h"

AutoOffset c_Offset;

void AutoOffset::Error(char* fmt, ...)
{
	va_list va_alist;
	char buf[256];

	va_start(va_alist, fmt);
	vsnprintf(buf, sizeof(buf), fmt, va_alist);
	va_end(va_alist);

	Sakura::Log::File("%s", buf);
	if (g_Engine.Con_Printf)
		g_Engine.Con_Printf("%s\n", buf);
}

int* AutoOffset::FindSkyTexNumber()
{
	return nullptr;
}

void Sakura_EngineStubs_Init()
{
	c_Offset.HLType = RENDERTYPE_UNDEFINED;
	c_Offset.dwSendPacketPointer = 0;
	c_Offset.dwSendPacketBackup = 0;
	c_Offset.dwSpeedPointer = 0;
}
