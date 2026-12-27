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


// Header for CTextSubstitute class

#ifndef __CTEXTSUBSTITUTE__MULBERRY__
#define __CTEXTSUBSTITUTE__MULBERRY__

#include "cdstring.h"
#include "cdustring.h"
#include "templs.h"

#include <stdint.h>
#include <vector>

namespace i18n
{

class CTextSubstitute
{
public:
	static bool	GetText(const unichar_t* str, size_t len, cdstring& txt);	// Get ascii text for an emoji or symbol
	static void	ReplaceText(cdustring& str, ulvector* offsets = NULL);		// Replace all emoji and symbols with their ascii text
	static void	MoveOffset(const ulvector& offsets, int& offset);			// Get where an offset is after replacing

private:
	typedef std::vector<uint32_t> CCharacters;

	static const char*	LookupTypographic(uint32_t wc);
	static const char*	LookupSmiley(uint32_t wc);
	static const char*	LookupEmoji(const CCharacters& chars);
	static size_t		FindEmoji(uint32_t wc);
	static size_t		GetLength(const unichar_t* str);
	static uint32_t		GetCharacter(const unichar_t*& str);
	static bool			AddEmoji(const CCharacters& chars, cdstring& txt);
};

}

#endif
