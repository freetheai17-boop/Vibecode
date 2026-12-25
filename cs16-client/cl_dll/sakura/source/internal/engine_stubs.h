#pragma once

#include "internal/platform.h"
#include "compat/engine_private.h"

#define RENDERTYPE_UNDEFINED	0
#define RENDERTYPE_SOFTWARE		1
#define RENDERTYPE_HARDWARE		2
#define RENDERTYPE_D3D			3

typedef void (*CL_Move_t)();
typedef void (*PreS_DynamicSound_t)(int, DWORD, char*, float*, float, float, int, int);
typedef void (*Netchan_TransmitBits_t)(netchan_t*, int, unsigned char*);
typedef void (*Screenshot_t)();
typedef void (*Snapshot_t)();

class AutoOffset
{
public:
	DWORD dwSendPacketPointer = 0;
	DWORD dwSendPacketBackup = 0;
	DWORD dwSpeedPointer = 0;
	BYTE HLType = RENDERTYPE_UNDEFINED;

	void Error(char* fmt, ...);
	int* FindSkyTexNumber();
};

extern AutoOffset c_Offset;

void Sakura_EngineStubs_Init();
