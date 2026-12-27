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


// Source for CTextSubstitute class

#include "CTextSubstitute.h"

#include "CEmojiTable.h"
#include "CSmileySubs.h"
#include "CTypographicSubs.h"
#include "CUnicodeFilter.h"

#include <algorithm>

using namespace i18n;

const uint32_t cTextSelector = 0xFE0E;
const uint32_t cEmojiSelector = 0xFE0F;
const uint32_t cJoiner = 0x200D;
const uint32_t cEuroSign = 0x20AC;

// Get ascii text for one character, which can be a sequence for an emoji
bool CTextSubstitute::GetText(const unichar_t* str, size_t len, cdstring& txt)
{
	// Get the characters without the selectors that only change their look
	CCharacters chars;
	for(size_t i = 0; i < len; i++)
	{
		uint32_t wc = str[i];
		if ((wc >= 0xD800) && (wc < 0xDC00) && (i + 1 < len))
			wc = 0x10000 + ((wc - 0xD800) << 10) + (str[++i] - 0xDC00);
		if ((wc != cTextSelector) && (wc != cEmojiSelector))
			chars.push_back(wc);
	}
	if (chars.empty())
		return false;

	// Euro is always shown as is - 8-bit text is treated as
	// iso-8859-15 for the Euro (see cdstring::FromISOToUTF8)
	if ((chars.size() == 1) && ((chars.front() < 0x100) || (chars.front() == cEuroSign)))
		return false;

	txt = cdstring::null_str;
	if (chars.size() == 1)
	{
		char mathc = MathLetterToAscii(chars.front());
		if (mathc)
		{
			txt = mathc;
			return true;
		}

		const char* sub = LookupTypographic(chars.front());
		if (sub)
		{
			txt = sub;
			return true;
		}

		return AddEmoji(chars, txt);
	}

	if (AddEmoji(chars, txt))
		return true;

	// Not a known sequence so do each one in it
	for(CCharacters::const_iterator iter = chars.begin(); iter != chars.end(); iter++)
	{
		if ((*iter != cJoiner) && !AddEmoji(CCharacters(1, *iter), txt))
			return false;
	}

	return true;
}

// Replace all emoji and symbols, and get where each part of the original now is
void CTextSubstitute::ReplaceText(cdustring& str, ulvector* offsets)
{
	std::vector<unichar_t> result;
	result.reserve(str.length() + 1);

	const unichar_t* p = str.c_str();
	while(*p)
	{
		size_t len = GetLength(p);
		size_t start = result.size();

		cdstring txt;
		bool replace = GetText(p, len, txt);
		if (replace)
		{
			// Those joined to it are each done on their own
			if (p[len] == cJoiner)
				len++;
			result.insert(result.end(), txt.c_str(), txt.c_str() + txt.length());
		}
		else
			result.insert(result.end(), p, p + len);

		if (offsets)
		{
			for(size_t i = 0; i < len; i++)
				offsets->push_back(replace ? start : start + i);
		}
		p += len;
	}

	if (offsets)
		offsets->push_back(result.size());
	result.push_back(0);
	str = &result.front();
}

void CTextSubstitute::MoveOffset(const ulvector& offsets, int& offset)
{
	if (offset >= 0)
		offset = offsets[std::min<size_t>(offset, offsets.size() - 1)];
}

// Get length of the longest known emoji at the start, or else of one character
size_t CTextSubstitute::GetLength(const unichar_t* str)
{
	const unichar_t* p = str;
	uint32_t first = GetCharacter(p);

	// Most text has no emoji
	if ((first < 0x100) && (*p < 0x100))
		return p - str;

	while((*p == cTextSelector) || (*p == cEmojiSelector))
		p++;

	size_t longest = p - str;
	for(size_t pos = FindEmoji(first); (pos < cEmojiTableSize) && (cEmojiTable[pos].codepoints[0] == first); pos++)
	{
		p = str;
		uint8_t i = 0;
		for(; i < cEmojiTable[pos].length; i++)
		{
			if (cEmojiTable[pos].codepoints[i] == cEmojiSelector)
				continue;
			if (!*p || (GetCharacter(p) != cEmojiTable[pos].codepoints[i]))
				break;
			while((*p == cTextSelector) || (*p == cEmojiSelector))
				p++;
		}
		if (i == cEmojiTable[pos].length)
			longest = std::max<size_t>(longest, p - str);
	}

	return longest;
}

uint32_t CTextSubstitute::GetCharacter(const unichar_t*& str)
{
	uint32_t wc = *str++;
	if ((wc >= 0xD800) && (wc < 0xDC00) && (*str >= 0xDC00) && (*str < 0xE000))
		wc = 0x10000 + ((wc - 0xD800) << 10) + (*str++ - 0xDC00);
	return wc;
}

bool CTextSubstitute::AddEmoji(const CCharacters& chars, cdstring& txt)
{
	const char* sub = (chars.size() == 1) ? LookupSmiley(chars.front()) : NULL;
	if (sub)
	{
		txt += "[";
		txt += sub;
		txt += "]";
		return true;
	}

	sub = LookupEmoji(chars);
	if (sub)
	{
		txt += "[:";
		txt += sub;
		txt += ":]";
		return true;
	}

	return false;
}

const char* CTextSubstitute::LookupTypographic(uint32_t wc)
{
	size_t lo = 0, hi = cTypographicSubsSize;
	while (lo < hi)
	{
		size_t mid = lo + (hi - lo) / 2;
		if (cTypographicSubs[mid].codepoint < wc)
			lo = mid + 1;
		else if (cTypographicSubs[mid].codepoint > wc)
			hi = mid;
		else
			return cTypographicSubs[mid].text;
	}
	return NULL;
}

const char* CTextSubstitute::LookupSmiley(uint32_t wc)
{
	size_t lo = 0, hi = cSmileySubsSize;
	while (lo < hi)
	{
		size_t mid = lo + (hi - lo) / 2;
		if (cSmileySubs[mid].codepoint < wc)
			lo = mid + 1;
		else if (cSmileySubs[mid].codepoint > wc)
			hi = mid;
		else
			return cSmileySubs[mid].text;
	}
	return NULL;
}

// Find first entry starting with a character
size_t CTextSubstitute::FindEmoji(uint32_t wc)
{
	size_t lo = 0, hi = cEmojiTableSize;
	while (lo < hi)
	{
		size_t mid = lo + (hi - lo) / 2;
		if (cEmojiTable[mid].codepoints[0] < wc)
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo;
}

const char* CTextSubstitute::LookupEmoji(const CCharacters& chars)
{
	// Look for the whole sequence
	for(size_t lo = FindEmoji(chars.front()); (lo < cEmojiTableSize) && (cEmojiTable[lo].codepoints[0] == chars.front()); lo++)
	{
		size_t matched = 0;
		uint8_t i = 0;
		for(; i < cEmojiTable[lo].length; i++)
		{
			if (cEmojiTable[lo].codepoints[i] == cEmojiSelector)
				continue;
			if ((matched == chars.size()) || (cEmojiTable[lo].codepoints[i] != chars[matched]))
				break;
			matched++;
		}
		if ((i == cEmojiTable[lo].length) && (matched == chars.size()))
			return cEmojiTable[lo].name;
	}
	return NULL;
}
