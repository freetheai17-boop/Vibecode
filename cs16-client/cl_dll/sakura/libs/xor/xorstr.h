/************************************************************************************************************************************
*
*
* 007 HOOK
* Code By: 007 + boy_scout
* msn: david_bs@live.com
* (c)2011
* www.etalking.com.ar
*
*
************************************************************************************************************************************/

#pragma once

#include <cstddef>
#include <cstdint>

///////////////////////////////////////////////////////////////////////////////////////////////////////////

#undef KEY
#undef BUFLEN

///////////////////////////////////////////////////////////////////////////////////////////////////////////

template <int XORSTART, int BUFLEN, unsigned int XREFKILLER>

///////////////////////////////////////////////////////////////////////////////////////////////////////////

class XorStr
{
	private: 
		 XorStr();
	public: 
		char s[BUFLEN];

		 XorStr(const char* xs);
#ifndef DEBUG_OPTION
		 ~XorStr(){ for(int i=0;i<BUFLEN;i++)s[i]=0;} // clear string from stack
#endif
};

///////////////////////////////////////////////////////////////////////////////////////////////////////////

template <int XORSTART, int BUFLEN, unsigned int XREFKILLER>

///////////////////////////////////////////////////////////////////////////////////////////////////////////

XorStr<XORSTART,BUFLEN,XREFKILLER>::XorStr(const char* xs)
{
	// Call sites pass ("ciphertext" + XREFKILLER). On 32-bit MSVC,
	// indexing with (i - XREFKILLER) as unsigned wrapped the pointer back.
	// On 64-bit that wraps only the 32-bit index and points ~4GB past the
	// string — segfault. Undo the offset with real pointer arithmetic.
	const char* p = xs - static_cast<std::ptrdiff_t>(static_cast<std::uint32_t>(XREFKILLER));
	int xvalue = XORSTART;
	int i = 0;
	for (; i < (BUFLEN - 1); i++) {
		s[i] = p[i] ^ xvalue;
		xvalue += 1;
		xvalue %= 256;
	}
	s[BUFLEN - 1] = 0;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
