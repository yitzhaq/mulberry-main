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


// Source for CUTF16 class

#include "CUTF16.h"

using namespace i18n;

uint32_t CUTF16::c_2_w(const unsigned char*& c)
{
	unsigned char c1 = *c++;
	unsigned char c2 = *c++;
	uint32_t wc = mBigEndian ? ((c1 << 8) | c2) : ((c2 << 8) | c1);

	// BOM detection for the first character only (external charset=utf-16 data).
	// 0xFEFF in current byte order = correct endianness, keep as-is.
	// 0xFFFE in current byte order = wrong endianness, switch.
	// The BOM is returned, as only the caller knows if there is any text after it.
	if (!mBOMChecked)
	{
		mBOMChecked = true;
		if (wc == 0xfffe)
		{
			// BOM indicates opposite endianness
			mBigEndian = !mBigEndian;
			wc = 0xfeff;
		}
	}

	// Lead and second words of characters that are more than 16-bits are returned as they are, and joined in NextChar()
	return wc;
}

int CUTF16::w_2_c(uint32_t wc, char* out)
{
	// Write out the two words of a character that is more than 16-bits
	if (wc >= 0x10000)
	{
		wc -= 0x10000;
		uint32_t wc1 = 0xd800 | (wc >> 10);
		uint32_t wc2 = 0xdc00 | (wc & 0x03ff);
		*out++ = (wc1 & 0xFF00) >> 8;
		*out++ = (wc1 & 0x00FF);
		*out++ = (wc2 & 0xFF00) >> 8;
		*out++ = (wc2 & 0x00FF);
		return 4;
	}

	// Just write out two bytes (always big endian)
	if ((wc != 0xfffe) && !((wc >= 0xd800) && (wc < 0xe000)))
	{
		*out++ = (wc & 0xFF00) >> 8;
		*out++ = (wc & 0x00FF);
		return 2;
	}
	else
		return -1;
}
