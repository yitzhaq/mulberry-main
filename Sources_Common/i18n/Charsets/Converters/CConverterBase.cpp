/*
    Copyright (c) 2007 Cyrus Daboo. All rights reserved.
    
    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at
    
        http://www.apache.org/licenses/LICENSE-2.0
    
    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/


// Source for CConverterBase class

#include "CConverterBase.h"

using namespace i18n;

char CConverterBase::undefined_charmap = '?';		// Undefined mapping character
wchar_t CConverterBase::undefined_wcharmap = L'?';	// Undefined mapping character

// Get next character, joining the two words of one that is more than 16-bits
uint32_t CConverterBase::NextChar(const unsigned char*& p, const unsigned char* q)
{
	uint32_t wc = c_2_w(p);
	if ((wc >= 0xd800) && (wc < 0xe000))
	{
		// Must have a lead word followed by a second word
		const unsigned char* next = p;
		uint32_t wc2 = ((wc < 0xdc00) && (next < q)) ? c_2_w(next) : 0;
		if ((wc2 < 0xdc00) || (wc2 >= 0xe000))
			return undefined_wcharmap;

		p = next;
		wc = 0x10000 + ((wc - 0xd800) << 10) + (wc2 - 0xdc00);
	}

	return wc;
}

void CConverterBase::ToUnicode(const char* str, size_t len, std::ostream& wout)
{
	// Must have valid input
	if (!str)
		return;

	// Convert each character
	const unsigned char* p = reinterpret_cast<const unsigned char*>(str);
	const unsigned char* q = p + len;
	bool bom_tested = false;
	while(p < q)
	{
		uint32_t wc = c_2_w(p);

		// Ignore byte order mark
		if (!bom_tested)
		{
			bom_tested = true;
			if (wc == 0xfeff)
				continue;
		}

		// Don't allow NULL's
		if (!wc)
		{
			// Went past the end if last characters were only a change of charset
			if (p > q)
				break;
			wc = undefined_wcharmap;
		}

#ifdef big_endian
		wout.put(wc >> 8);
		wout.put(wc & 0x00FF);
#else
		wout.put(wc & 0x00FF);
		wout.put(wc >> 8);
#endif
	}
}

void CConverterBase::FromUnicode(const wchar_t* wstr, size_t wlen, std::ostream& out)
{
	// Must have valid input
	if (!wstr)
		return;

	// Initialise the converter
	init_w_2_c(out);

	// Convert each character
	const wchar_t* p = wstr;
	const wchar_t* q = p + wlen;
	while(p < q)
	{
		char bout[32];
		int len = map_w_2_c(*p++, bout);
		for(int i = 0; i < len; i++)
			out.put(bout[i]);
	}

	// Finalise the converter
	finish_w_2_c(out);
}

void CConverterBase::ToUTF16(const char* str, size_t len, std::ostream& wout)
{
	// Must have valid input
	if (!str)
		return;

	// Convert each character
	const unsigned char* p = reinterpret_cast<const unsigned char*>(str);
	const unsigned char* q = p + len;
	while(p < q)
	{
		uint32_t wc = c_2_w(p);

		// Don't allow NULL's
		if (!wc)
		{
			// Went past the end if last characters were only a change of charset
			if (p > q)
				break;
			wc = undefined_wcharmap;
		}

		if (wc < 0x10000)
		{
#ifdef big_endian
			wout.put((wc & 0xFF00) >> 8);
			wout.put(wc & 0x00FF);
#else
			wout.put(wc & 0x00FF);
			wout.put((wc & 0xFF00) >> 8);
#endif
		}
		else if (wc > 0x10FFFF)
		{
#ifdef big_endian
			wout.put('\0');
			wout.put('?');
#else
			wout.put('?');
			wout.put('\0');
#endif
		}
		else
		{
			wc -= 0x10000;
			uint32_t wc1 = 0xD800 | ((wc & 0x000FFC00) >> 10);
			uint32_t wc2 = 0xDC00 | (wc & 0x000003FF);

#ifdef big_endian
			wout.put((wc1 & 0xFF00) >> 8);
			wout.put(wc1 & 0x00FF);
			wout.put((wc2 & 0xFF00) >> 8);
			wout.put(wc2 & 0x00FF);
#else
			wout.put(wc1 & 0x00FF);
			wout.put((wc1 & 0xFF00) >> 8);
			wout.put(wc2 & 0x00FF);
			wout.put((wc2 & 0xFF00) >> 8);
#endif
		}
	}
}

void CConverterBase::FromUTF16(const unsigned short* str, size_t ulen, std::ostream& out)
{
	// Must have valid input
	if (!str)
		return;

	// Convert each character
	const unsigned short* p = str;
	unsigned long charlen = 0;
	wchar_t wc = 0;
	while(*p)
	{
		if (charlen == 0)
		{
			// Look for mbcs ranges
			if ((*p < 0xD800) || (*p > 0xDFFF))
			{
				charlen = 1;
				wc = *p;
			}
			else if (*p < 0xDC00)
			{
				// Must be valid
				charlen = 2;
				wc = (*p & 0x03FF) << 10;
			}
			else
			{
				// Sequence error
				charlen = 1;
				wc = '?';
			}
		}
		else
		{
			// Must be valid
			if ((*p >= 0xDC00) && (*p <= 0xDFFF))
			{
				wc |= (*p & 0x03FF);
			}
			else
				wc = '?';
		}
		
		// Bump ptr
		p++;
		
		// Reduce byte remaining count and write it out if done
		if (!--charlen)
		{
			char bout[32];
			int len = map_w_2_c(wc, bout);
			for(int i = 0; i < len; i++)
				out.put(bout[i]);
		}
	}
}

void CConverterBase::ToUTF8(const char* str, size_t len, std::ostream& out)
{
	// Must have valid input
	if (!str)
		return;

	// Convert each character
	const unsigned char* p = reinterpret_cast<const unsigned char*>(str);
	const unsigned char* q = p + len;
	bool bom_tested = false;
	while(p < q)
	{
		uint32_t wp = NextChar(p, q);

		// Ignore byte order mark
		if (!bom_tested)
		{
			bom_tested = true;
			if (wp == 0xfeff)
				continue;
		}

		// Don't allow NULL's
		if (!wp)
			continue;

		if (wp < 0x80)
		{
			// Write 1 to buffer
			unsigned char c = wp;
			out.put(c);
		}
		else if (wp < 0x800)
		{
			// Write 2 to buffer
			unsigned char c = 0xc0 | (wp >> 6);
			out.put(c);

			c = 0x80 | (wp & 0x3f);
			out.put(c);
		}
		else if (wp < 0x10000)
		{
			// Write 3 to buffer
			unsigned char c = 0xe0 | (wp >> 12);
			out.put(c);

			c = 0x80 | ((wp >> 6) & 0x3f);
			out.put(c);

			c = 0x80 | (wp & 0x3f);
			out.put(c);
		}
		else
		{
			// Write 4 to buffer
			unsigned char c = 0xf0 | (wp >> 18);
			out.put(c);

			c = 0x80 | ((wp >> 12) & 0x3f);
			out.put(c);

			c = 0x80 | ((wp >> 6) & 0x3f);
			out.put(c);

			c = 0x80 | (wp & 0x3f);
			out.put(c);
		}
	}
}

void CConverterBase::FromUTF8(const char* str, size_t len, std::ostream& out)
{
	// Must have valid input
	if (!str)
		return;

	// Convert each character
	const char* p = str;
	unsigned long charlen = 0;
	wchar_t wc = 0;
	while(*p)
	{
		unsigned char mask = 0x3f;
		if (charlen == 0)
		{
			// Determine length of utf8 encoded wchar_t
			if ((*p & 0xf0 ) == 0xe0)
			{
				charlen = 3;
				mask = 0x0f;
			}
			else if ((*p & 0xe0 ) == 0xc0)
			{
				charlen = 2;
				mask = 0x1f;
			}
			else
			{
				charlen = 1;
				mask = 0x7f;
			}

			// Reset char
			wc = 0;
		}

		// Convert the byte
		wc <<= 6;
		wc |= (*p & mask);
		
		// Bump ptr
		p++;
		
		// Reduce byte remaining count and write it out if done
		if (!--charlen)
		{
			char bout[32];
			int len = map_w_2_c(wc, bout);
			for(int i = 0; i < len; i++)
				out.put(bout[i]);
		}
	}
}

int CConverterBase::map_w_2_c(uint32_t wc, char* out)
{
	int len = w_2_c(wc, out);
	return (len < 0) ? w_2_c(undefined_charmap, out) : len;
}

void CConverterBase::init_w_2_c(std::ostream& out)
{
}

void CConverterBase::finish_w_2_c(std::ostream& out)
{
}
