#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <cmath>
#include <cctype>
#include <cstdarg>
#include <algorithm>
#include <string>
#include <vector>
#include <map>
#include <deque>
#include <array>
#include <list>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iostream>
#include <unordered_map>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
// GoldSrc uses HSPRITE as an int handle; windows.h must not steal the name.
#  ifndef HSPRITE
#    define HSPRITE SAKURA_PLATFORM_WINDOWS_HSPRITE
#    define SAKURA_PLATFORM_RESTORE_HSPRITE 1
#  endif
#  include <windows.h>
#  ifdef SAKURA_PLATFORM_RESTORE_HSPRITE
#    undef HSPRITE
#    undef SAKURA_PLATFORM_RESTORE_HSPRITE
#  endif
#else
#  include <strings.h>
#endif

#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#ifndef MAX_OSPATH
#define MAX_OSPATH 260
#endif

#ifndef _WIN32
typedef uint32_t DWORD;
typedef int BOOL;
typedef unsigned char BYTE;
typedef void* PVOID;
typedef void* HINSTANCE;
typedef unsigned int UINT;
typedef unsigned long ULONG;
#  ifndef TRUE
#    define TRUE 1
#    define FALSE 0
#  endif
#endif

inline DWORD Sakura_GetTickCount() {
  // filled from engine time via sakura_runtime
  extern float Sakura_ClientTimeMs();
  return (DWORD)Sakura_ClientTimeMs();
}
#ifdef GetTickCount
#undef GetTickCount
#endif
#define GetTickCount Sakura_GetTickCount

#ifndef _WIN32
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define stricmp strcasecmp
#define strnicmp strncasecmp
inline void ZeroMemory(void* p, size_t n) { memset(p, 0, n); }
inline void RtlZeroMemory(void* p, size_t n) { memset(p, 0, n); }
inline void CopyMemory(void* d, const void* s, size_t n) { memcpy(d, s, n); }
inline void RtlCopyMemory(void* d, const void* s, size_t n) { memcpy(d, s, n); }
inline int lstrcmpA(const char* a, const char* b) { return strcmp(a, b); }
inline int lstrlenA(const char* s) { return s ? (int)strlen(s) : 0; }
inline char* _strlwr(char* s)
{
	if (!s) return s;
	for (char* p = s; *p; ++p)
		*p = (char)tolower((unsigned char)*p);
	return s;
}
#endif

// sprintf_s etc
#ifndef _WIN32
inline int sprintf_s(char* dest, size_t destsz, const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int r = vsnprintf(dest, destsz, fmt, ap);
  va_end(ap);
  return r;
}
template <size_t N>
inline int sprintf_s(char (&dest)[N], const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int r = vsnprintf(dest, N, fmt, ap);
  va_end(ap);
  return r;
}
#define vsprintf_s vsnprintf
inline int strcat_s(char* dest, size_t destsz, const char* src) {
  if (!dest || !src || destsz == 0) return 1;
  strncat(dest, src, destsz - strlen(dest) - 1);
  return 0;
}
template <size_t N>
inline int strcat_s(char (&dest)[N], const char* src) {
  return strcat_s(dest, N, src);
}
#endif

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

template <typename A, typename B>
inline auto min(const A& a, const B& b) -> decltype(a < b ? a : b)
{
	return a < b ? a : b;
}

template <typename A, typename B>
inline auto max(const A& a, const B& b) -> decltype(a > b ? a : b)
{
	return a > b ? a : b;
}

inline void Sakura_NormalizeSlashes(char* path) {
  if (!path) return;
  for (; *path; ++path) {
    if (*path == '\\') *path = '/';
  }
}

inline std::string Sakura_NormalizeSlashes(std::string path) {
  for (char& c : path) {
    if (c == '\\') c = '/';
  }
  return path;
}
