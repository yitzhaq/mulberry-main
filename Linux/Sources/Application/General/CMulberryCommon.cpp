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


// CMulberryCommon.cpp

#include "CMulberryCommon.h"

#include "CMulberryApp.h"
#include "CPreferences.h"
#include "CSoundManager.h"

#include <JPainter.h>
#include <JXWindow.h>
#include <stdio.h>
#include <JPoint.h>
#include <JRect.h>
#include <JXDisplay.h>
#include <JXFontManager.h>
#include <JString16.h>

#include <algorithm>
#include <string>

#include "CTextSubstitute.h"
#include "CUnicodeFilter.h"
#include "CUTF8.h"
#include "cdustring.h"

cdstring FilterUTF8ForDisplay(const char* txt)
{
	// Subject can be very long and adding to a cdstring counts it each time
	std::string result;
	result.reserve(::strlen(txt));

	i18n::CUTF8 utf8;
	const unsigned char* p = reinterpret_cast<const unsigned char*>(txt);
	const unsigned char* q = p + ::strlen(txt);

	while (p < q)
	{
		const unsigned char* start = p;
		uint32_t wc = utf8.c_2_w(p);

		if (IsUnicodeLineSeparator(wc))
			result += ' ';
		else if (IsInvalidUnicode(wc))
			result += '?';
		else if (!IsInvisibleUnicode(wc))
			result.append((const char*)start, p - start);
	}

	return result;
}

// Get the text JX draws for a character
static JBoolean GetEmojiText(const JCharacter16* str, const JSize charCount, JString* text)
{
	cdstring txt;
	if (!i18n::CTextSubstitute::GetText(str, charCount, txt))
		return kJFalse;

	*text = txt.c_str();
	return kJTrue;
}

void ResetEmojiDisplay()
{
	const JXFontManager* mgr = CMulberryApp::sApp->GetCurrentDisplay()->GetXFontManager();

	JXSubstituteFonts::EmojiStyle style = JXSubstituteFonts::kTextEmoji;
	switch(CPreferences::sPrefs->mEmojiStyle.GetValue().GetValue())
	{
	case eEmojiColour:
		// Use text if there is no font for it
		if (mgr->HasColorEmoji())
			style = JXSubstituteFonts::kColorEmoji;
		break;
	case eEmojiBlackWhite:
		style = JXSubstituteFonts::kBlackWhiteEmoji;
		break;
	case eEmojiText:
	default:
		break;
	}

	mgr->SetEmojiStyle(style, GetEmojiText);
}

void MessageBeep(int i)
{
	CMulberryApp::sApp->GetCurrentDisplay()->Beep();
}

// Take out what is left of characters that were only cut in half
static void RemoveCutCharacters(cdustring& str, const cdustring& original)
{
	// Get the parts at the start and end that were not cut
	size_t len = original.length();
	size_t shorter = std::min(str.length(), len);
	size_t head = 0;
	while((head < shorter) && (str.c_str()[head] == original.c_str()[head]))
		head++;
	size_t tail = 0;
	while((tail < shorter - head) && (str.c_str()[str.length() - tail - 1] == original.c_str()[len - tail - 1]))
		tail++;

	// See if they stop inside a character
	size_t head_cut = 0;
	size_t tail_cut = 0;
	size_t end = 0;
	for(size_t start = 0; start < len; start = end)
	{
		end = start + JGetCharacterLength(original.c_str() + start, len - start);
		if ((start < head) && (end > head))
			head_cut = head - start;
		if ((start < len - tail) && (end > len - tail))
			tail_cut = end - (len - tail);
	}

	// Do end first so that the start does not move
	str.erase(str.length() - tail, tail_cut);
	str.erase(head - head_cut, head_cut);
}

// Draw clipped string if too long
void DrawClippedStringUTF8(JPainter* pDC, const char* theTxt, const JPoint& start, const JRect& clip,
						EDrawStringAlignment align, EDrawStringClip clip_string)
{
	// Take out characters that only control text layout
	cdstring filtered = FilterUTF8ForDisplay(theTxt);

	// Get utf16 string
	cdustring utf16(filtered.c_str());

	// Adjust width for slop
	const unsigned long cSlop = 4;
	long width = clip.right - start.x - cSlop;
	size_t len = utf16.length();

	// Check actual width against allowed width
	int str_width = pDC->GetStringWidth16(utf16.c_str());
	if ((str_width < width) || (len < 2))
	{
		JPainter::HAlignment alignment;
		switch(align)
		{
		case eDrawString_Left:
		case eDrawStringJustify:
			alignment = JPainter::kHAlignLeft;
			break;
		case eDrawString_Center:
			alignment = JPainter::kHAlignCenter;
			break;
		case eDrawString_Right:
			alignment = JPainter::kHAlignRight;
			break;
		}

		// String will fit - draw unmodified
		pDC->String16(JPoint(start.x, start.y), utf16.c_str(), width, alignment);
	}
	else
	{
		// Limit length of string to be modified
		unichar_t* str = utf16.c_str_mod();
		if (len > 255)
		{
			len = 255;
			str[len] = 0;
		}
		cdustring original(str);

		switch(clip_string)
		{
		case eClipString_Left:
			// Put 3 '.' at start of string
			if (len)
				str[0] = '.';
			if (len > 1)
				str[1] = '.';
			if (len > 2)
				str[2] = '.';
			break;

		case eClipString_Center:
			// Put 3 '.' at start of string
			if (len)
				str[len/2] = '.';
			if (len > 1)
				str[len/2 - 1] = '.';
			if (len > 2)
				str[len/2 + 1] = '.';
			break;
		
		case eClipString_Right:
			// Put 3 '.' at end of string
			if (len)
				str[len-1] = '.';
			if (len > 1)
				str[len-2] = '.';
			if (len > 2)
				str[len-3] = '.';
			break;
		}

		// Reduce length of string and recalculate width
		for(; len > 0; len--)
		{
			if ((long) pDC->GetStringWidth16(str) < width)
				break;

			switch(clip_string)
			{
			case eClipString_Left:
				// Move string one char to left
				::memmove(&str[0], &str[1], len * sizeof(unichar_t));

				// Shorten string
				if (len > 2)
					str[2] = '.';
				break;
			
			case eClipString_Center:
			{
				// Move string one char to left at its center
				unsigned long center = len/2;
				::memmove(&str[center], &str[center + 1], (len - center) * sizeof(unichar_t));
				if (center)
					str[center - 1] = '.';
				if (center < len - 1)
					str[center + 1] = '.';
				break;
			}

			case eClipString_Right:
				// Add another period
				if (len > 3)
					str[len-3] = '.';

				// Shorten string
				str[len] = 0;
				break;
			}
		}

		// Draw clipped string
		cdustring clipped(str);
		RemoveCutCharacters(clipped, original);
		pDC->String16(JPoint(start.x, start.y), clipped.c_str(), width, JPainter::kHAlignLeft);
	}

}

void MoveWindowBy(JXWindow* pWnd, int dx, int dy, bool redraw)
{
	pWnd->Move(dx,dy);
	if (redraw)
		pWnd->Refresh();
}

void ResizeWindowBy(JXWindow* pWnd, int dx, int dy, bool redraw)
{
	pWnd->AdjustSize(dx, dy);
	if (redraw)
		pWnd->Refresh();
}

// Make sure some portion of title bar is on screen
void RectOnScreen(JRect& rect)
{
	// Get screen bounds
	JRect desktop = CMulberryApp::sApp->GetCurrentDisplay()->GetBounds();
	desktop.right -= 32;
	desktop.bottom -= 32;

	JPoint pt(rect.left, rect.top);

	if (!desktop.Contains(pt))
	{
		JPoint diff(0, 0);

		if (rect.left < desktop.left)
			diff.x = desktop.left - rect.left;
		else if (rect.left > desktop.right)
			diff.x = desktop.right - rect.left;

		if (rect.top < desktop.top)
			diff.y = desktop.top - rect.top;
		else if (rect.top > desktop.bottom)
			diff.y = desktop.bottom - rect.top;

		rect.Shift(diff.x, diff.y);
	}
}

cdstring GetNumericFormat(unsigned long number)
{
	cdstring result;
	result.reserve(64);
	if (number >= 10000000UL)
		::snprintf(result.c_str_mod(), 64, "%lu M", (number >> 20) + (number & (1L << 19) ? 1 : 0));
	else if (number >= 10000UL)
		::snprintf(result.c_str_mod(), 64, "%lu K", (number >> 10) + (number & (1L << 9) ? 1 : 0));
	else
		::snprintf(result.c_str_mod(), 64, "%lu", number);
	
	return result;
}

void PlayNamedSound(const char* name)
{
	if (!name || !*name || !CSoundManager::sSoundManager.PlaySound(name))
		::MessageBeep(-1);
}

StNoRedraw::StNoRedraw(JXWidget* inPane)
{
	mPane		= inPane;

	if (inPane != NULL)
	{
		mSaveState = inPane->IsVisible();
		inPane->SetVisibleState(kFalse);
	}
}

StNoRedraw::~StNoRedraw()
{
	if (mPane != NULL)
	{
		mPane->SetVisibleState(mSaveState);
		if (mSaveState == kTrue)
			mPane->Refresh();
	}
}
