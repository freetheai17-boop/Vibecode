#pragma once

// Minimal BASS type stand-ins so kill-sound / Lua sound bindings still compile
// without the Windows BASS DLL. All playback is stubbed when SAKURA_NO_BASS is set.

#ifndef SAKURA_NO_BASS
#define SAKURA_NO_BASS 1
#endif

typedef DWORD HSTREAM;
typedef DWORD HSAMPLE;
typedef DWORD HCHANNEL;

typedef struct {
	float volume;
} BASS_SAMPLE;

#define BASS_ATTRIB_VOL 2

inline BOOL BASS_Init(int, DWORD, DWORD, void*, void*) { return TRUE; }
inline int BASS_ErrorGetCode() { return 0; }
inline HSTREAM BASS_StreamCreateFile(BOOL, const char*, DWORD, DWORD, DWORD) { return 0; }
inline BOOL BASS_StreamFree(HSTREAM) { return TRUE; }
inline BOOL BASS_SampleFree(HSAMPLE) { return TRUE; }
inline BOOL BASS_Free() { return TRUE; }
inline HSAMPLE BASS_SampleLoad(BOOL, const char*, DWORD, DWORD, DWORD, DWORD) { return 0; }
inline BOOL BASS_SampleGetInfo(HSAMPLE, BASS_SAMPLE*) { return TRUE; }
inline BOOL BASS_SampleSetInfo(HSAMPLE, BASS_SAMPLE*) { return TRUE; }
inline HCHANNEL BASS_SampleGetChannel(HSAMPLE, BOOL) { return 0; }
inline BOOL BASS_ChannelPlay(DWORD, BOOL) { return TRUE; }
inline BOOL BASS_ChannelSetAttribute(DWORD, DWORD, float) { return TRUE; }
