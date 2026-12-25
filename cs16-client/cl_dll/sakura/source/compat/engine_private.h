#pragma once

#include "internal/platform.h"
#include "sakura_sdk.h"

// Thin GoldSrc-private stubs. Only the fields Sakura feature code actually reads
// are populated; the rest exist so leftover references still compile.

#ifndef SAKURA_CMD_BACKUP
#define SAKURA_CMD_BACKUP 64
#endif

typedef struct sakura_runcmd_s
{
	usercmd_s cmd;
	float senttime;
	float receivedtime;
	float frame_lerp;
	int processedfuncs;
	int heldback;
	int sendsize;
} sakura_runcmd_t;

typedef struct sakura_frame_s
{
	double receivedtime;
	double latency;
	int invalid;
	int choked;
	double time;
} sakura_frame_t;

typedef struct client_state_s
{
	int validsequence;
	int parsecount;
	int parsecountmod;
	double time;
	double oldtime;
	sakura_frame_t frames[SAKURA_CMD_BACKUP];
	sakura_runcmd_t commands[SAKURA_CMD_BACKUP];
	char levelname[40];
} client_state_t;

typedef struct netchan_s
{
	int incoming_sequence;
	int incoming_acknowledged;
	int outgoing_sequence;
} netchan_t;

typedef struct client_static_s
{
	int state;
	netchan_t netchan;
} client_static_t;
