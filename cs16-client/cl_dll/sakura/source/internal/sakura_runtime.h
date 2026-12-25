#pragma once

#include "internal/platform.h"

struct playermove_s;
typedef struct playermove_s playermove_t;

extern playermove_t* sakura_pmove;
extern bool sakura_sendpacket;
extern bool sakura_initialized;

void Sakura_Init();
void Sakura_Shutdown();
void Sakura_VidInit();
float Sakura_ClientTimeMs();
void Sakura_UpdateEngineStubs();

// Fakelag choke: Xash calls Sakura_CL_SendPacket and holds back when false.
void bSendpacket(bool status);

// Speedhack: AdjustSpeed stores a scale; Xash applies via Sakura_CL_SpeedScale.
void AdjustSpeed(double speed);
double Sakura_GetSpeedScale(void);

void Sakura_RenderMenu();
