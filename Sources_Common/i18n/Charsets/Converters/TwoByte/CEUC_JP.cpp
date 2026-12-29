/*
    Copyright (c) 2026 Mulberry contributors. All rights reserved.
    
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


// Source for CEUC_JP class

#include "CEUC_JP.h"

using namespace i18n;

uint32_t CEUC_JP::c_2_w(const unsigned char*& c)
{
	// Check for ASCII
	unsigned char c1 = *c++;
	if (c1 < 0x80)
		return c1;

	// Check for JIS_0201 katakana
	else if (c1 == 0x8E)
	{
		if (*c >= 0xA1 && *c <= 0xDF)
			return mJIS0201_Converter.c_2_w(c);
	}

	// Check for JIS_0212 - there is no table for that
	else if (c1 == 0x8F)
	{
		if (*c >= 0xA1)
			c++;
		if (*c >= 0xA1)
			c++;
	}

	// Check for JIS_0208
	else if (c1 >= 0xA1 && *c >= 0xA1)
	{
		unsigned char buf[3];
		buf[0] = c1 & 0x7F;
		buf[1] = *c++ & 0x7F;
		buf[2] = 0;
		const unsigned char* bufp = &buf[0];
		return mJIS0208_Converter.c_2_w(bufp);
	}

	return undefined_wcharmap;
}

int CEUC_JP::w_2_c(uint32_t wc, char* out)
{
	// Try ASCII
	if (wc < 0x0080)
	{
		*out++ = wc;
		return 1;
	}

	// Try JIS_0201 katakana next
	if (wc >= 0xFF61 && wc <= 0xFF9F)
	{
		*out++ = (char)0x8E;
		mJIS0201_Converter.w_2_c(wc, out);
		return 2;
	}

	// Try JIS_0208 next
	char cbuf[2];
	if (mJIS0208_Converter.w_2_c(wc, cbuf) == 2)
	{
		if ((cbuf[0] >= 0x21 && cbuf[0] <= 0x74) && (cbuf[1] >= 0x21 && cbuf[1] <= 0x7E))
		{
			*out++ = cbuf[0] | 0x80;
			*out = cbuf[1] | 0x80;
			return 2;
		}
	}

	return -1;
}
