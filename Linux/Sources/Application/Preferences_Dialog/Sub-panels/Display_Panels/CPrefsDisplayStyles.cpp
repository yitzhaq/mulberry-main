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


// Source for CPrefsDisplayStyles class

#include "CPrefsDisplayStyles.h"

#include "CPreferences.h"
#include "CPreferencesDialog.h"
#include "CTextDisplay.h"

#include "JXColorButton.h"
#include "TPopupMenu.h"

#include <JXDisplay.h>
#include <JXEngravedRect.h>
#include <JXFontManager.h>
#include <JXStaticText.h>
#include <JXTextCheckbox.h>
#include <JXUpRect.h>

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// Default constructor
CPrefsDisplayStyles::CPrefsDisplayStyles(JXContainer* enclosure,
								const HSizingOption hSizing, 
								const VSizingOption vSizing,
								const JCoordinate x, const JCoordinate y,
								const JCoordinate w, const JCoordinate h) 
	: CPrefsDisplayPanel(enclosure, hSizing, vSizing, x, y, w, h)
{
}

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CPrefsDisplayStyles::OnCreate()
{
// begin JXLayout1

    JXStaticText* obj1 =
        new JXStaticText("Colour:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(85),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(85,50),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj1 != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Bold", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(150),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(150,35),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj2 != NULL );

    JXStaticText* obj3 =
        new JXStaticText("Italic", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(190,35),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj3 != NULL );

    JXStaticText* obj4 =
        new JXStaticText("Under", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(226),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(226,45),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj4 != NULL );

    JXStaticText* obj5 =
        new JXStaticText("URL:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(33), JXWidget::ScaleLayoutSpan(10,67),JXWidget::ScaleLayoutSpan(33,20));
    assert( obj5 != NULL );

    mURLColour =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(90),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(90,40),JXWidget::ScaleLayoutSpan(30,20));
    assert( mURLColour != NULL );

    mURLBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(155),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(155,20),JXWidget::ScaleLayoutSpan(30,20));
    assert( mURLBold != NULL );

    mURLItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(195),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(195,20),JXWidget::ScaleLayoutSpan(30,20));
    assert( mURLItalic != NULL );

    mURLUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(235),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(235,20),JXWidget::ScaleLayoutSpan(30,20));
    assert( mURLUnderline != NULL );

    JXStaticText* obj6 =
        new JXStaticText("URL Seen:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(58), JXWidget::ScaleLayoutSpan(10,77),JXWidget::ScaleLayoutSpan(58,20));
    assert( obj6 != NULL );

    mURLSeenColour =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(90),JXWidget::ScaleLayout(55), JXWidget::ScaleLayoutSpan(90,40),JXWidget::ScaleLayoutSpan(55,20));
    assert( mURLSeenColour != NULL );

    mURLSeenBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(155),JXWidget::ScaleLayout(55), JXWidget::ScaleLayoutSpan(155,20),JXWidget::ScaleLayoutSpan(55,20));
    assert( mURLSeenBold != NULL );

    mURLSeenItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(195),JXWidget::ScaleLayout(55), JXWidget::ScaleLayoutSpan(195,20),JXWidget::ScaleLayoutSpan(55,20));
    assert( mURLSeenItalic != NULL );

    mURLSeenUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(235),JXWidget::ScaleLayout(55), JXWidget::ScaleLayoutSpan(235,20),JXWidget::ScaleLayoutSpan(55,20));
    assert( mURLSeenUnderline != NULL );

    JXStaticText* obj7 =
        new JXStaticText("Header:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(83), JXWidget::ScaleLayoutSpan(10,77),JXWidget::ScaleLayoutSpan(83,20));
    assert( obj7 != NULL );

    mHeaderColour =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(90),JXWidget::ScaleLayout(80), JXWidget::ScaleLayoutSpan(90,40),JXWidget::ScaleLayoutSpan(80,20));
    assert( mHeaderColour != NULL );

    mHeaderBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(155),JXWidget::ScaleLayout(80), JXWidget::ScaleLayoutSpan(155,20),JXWidget::ScaleLayoutSpan(80,20));
    assert( mHeaderBold != NULL );

    mHeaderItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(195),JXWidget::ScaleLayout(80), JXWidget::ScaleLayoutSpan(195,20),JXWidget::ScaleLayoutSpan(80,20));
    assert( mHeaderItalic != NULL );

    mHeaderUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(235),JXWidget::ScaleLayout(80), JXWidget::ScaleLayoutSpan(235,20),JXWidget::ScaleLayoutSpan(80,20));
    assert( mHeaderUnderline != NULL );

    JXStaticText* obj8 =
        new JXStaticText("Styled Tags:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(108), JXWidget::ScaleLayoutSpan(10,77),JXWidget::ScaleLayoutSpan(108,20));
    assert( obj8 != NULL );

    mTagColour =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(90),JXWidget::ScaleLayout(105), JXWidget::ScaleLayoutSpan(90,40),JXWidget::ScaleLayoutSpan(105,20));
    assert( mTagColour != NULL );

    mTagBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(155),JXWidget::ScaleLayout(105), JXWidget::ScaleLayoutSpan(155,20),JXWidget::ScaleLayoutSpan(105,20));
    assert( mTagBold != NULL );

    mTagItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(195),JXWidget::ScaleLayout(105), JXWidget::ScaleLayoutSpan(195,20),JXWidget::ScaleLayoutSpan(105,20));
    assert( mTagItalic != NULL );

    mTagUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(235),JXWidget::ScaleLayout(105), JXWidget::ScaleLayoutSpan(235,20),JXWidget::ScaleLayoutSpan(105,20));
    assert( mTagUnderline != NULL );

    JXStaticText* obj9 =
        new JXStaticText("Selections:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(133), JXWidget::ScaleLayoutSpan(10,77),JXWidget::ScaleLayoutSpan(133,20));
    assert( obj9 != NULL );

    mSelectionColour =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(90),JXWidget::ScaleLayout(130), JXWidget::ScaleLayoutSpan(90,40),JXWidget::ScaleLayoutSpan(130,20));
    assert( mSelectionColour != NULL );

    JXUpRect* obj10 =
        new JXUpRect(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(165), JXWidget::ScaleLayoutSpan(15,175),JXWidget::ScaleLayoutSpan(165,25));
    assert( obj10 != NULL );

    JXStaticText* obj11 =
        new JXStaticText("Recognise URL Schemes", obj10,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(15,15),JXWidget::ScaleLayoutSpan(165,2), JXWidget::ScaleLayoutSpan(30,150),JXWidget::ScaleLayoutSpan(167,20));
    assert( obj11 != NULL );

    mURLs =
        new CTextInputDisplay(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(190), JXWidget::ScaleLayoutSpan(15,175),JXWidget::ScaleLayoutSpan(190,105));
    assert( mURLs != NULL );

    JXStaticText* obj12 =
        new JXStaticText("Emoji and Symbols:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(210),JXWidget::ScaleLayout(170), JXWidget::ScaleLayoutSpan(210,150),JXWidget::ScaleLayoutSpan(170,20));
    assert( obj12 != NULL );

    mEmojiStyle =
        new HPopupMenu("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(210),JXWidget::ScaleLayout(190), JXWidget::ScaleLayoutSpan(210,155),JXWidget::ScaleLayoutSpan(190,25));
    assert( mEmojiStyle != NULL );

// end JXLayout1

	// Get controls
	GetControls(mURL, mURLColour, mURLBold, mURLItalic, mURLUnderline);
	GetControls(mURLSeen, mURLSeenColour, mURLSeenBold, mURLSeenItalic, mURLSeenUnderline);
	GetControls(mHeader, mHeaderColour, mHeaderBold, mHeaderItalic, mHeaderUnderline);
	GetControls(mTag, mTagColour, mTagBold, mTagItalic, mTagUnderline);

	mURLColour->SetDirector(CPreferencesDialog::sPrefsDlog);
	mURLSeenColour->SetDirector(CPreferencesDialog::sPrefsDlog);
	mHeaderColour->SetDirector(CPreferencesDialog::sPrefsDlog);
	mTagColour->SetDirector(CPreferencesDialog::sPrefsDlog);
	mSelectionColour->SetDirector(CPreferencesDialog::sPrefsDlog);

	mEmojiStyle->SetMenuItems("Colour | Black & White | ASCII Text");
}

// Set prefs
void CPrefsDisplayStyles::SetData(void* data)
{
	CPreferences* copyPrefs = (CPreferences*) data;

	// Copy info
	SetStyle(mURL, copyPrefs->mURLStyle.GetValue());
	SetStyle(mURLSeen, copyPrefs->mURLSeenStyle.GetValue());
	SetStyle(mHeader, copyPrefs->mHeaderStyle.GetValue());
	SetStyle(mTag, copyPrefs->mTagStyle.GetValue());
	mSelectionColour->SetColor(copyPrefs->mSelectionColour.GetValue());

	cdstring urls;
	for(unsigned long i = 0; i < copyPrefs->mRecognizeURLs.GetValue().size(); i++)
	{
		urls += copyPrefs->mRecognizeURLs.GetValue()[i];
		urls += '\n';
	}
	mURLs->SetText(urls);

	// Text is used if there is no font for colour
	EEmojiStyle style = copyPrefs->mEmojiStyle.GetValue().GetValue();
	if (!GetDisplay()->GetXFontManager()->HasColorEmoji())
	{
		mEmojiStyle->DisableItem(eEmojiColour + 1);
		if (style == eEmojiColour)
			style = eEmojiText;
	}
	mEmojiStyle->SetValue(style + 1);
}

// Force update of prefs
bool CPrefsDisplayStyles::UpdateData(void* data)
{
	CPreferences* copyPrefs = (CPreferences*) data;

	// Copy info from panel into prefs
	SStyleTraits temp;
	copyPrefs->mURLStyle.SetValue(GetStyle(mURL, temp));
	copyPrefs->mURLSeenStyle.SetValue(GetStyle(mURLSeen, temp));
	copyPrefs->mHeaderStyle.SetValue(GetStyle(mHeader, temp));
	copyPrefs->mTagStyle.SetValue(GetStyle(mTag, temp));
	copyPrefs->mSelectionColour.SetValue(mSelectionColour->GetColor());

	// Only copy text if dirty
	{
		// Tokenise text to get each line
		cdstring txt = mURLs->GetText();

		char* s = ::strtok(txt.c_str_mod(), "\n");
		cdstrvect accumulate;
		while(s)
		{
			cdstring copyStr(s);
			accumulate.push_back(copyStr);

			s = ::strtok(nil, "\n");
		}
		copyPrefs->mRecognizeURLs.SetValue(accumulate);
	}

	// Keep colour if text is only used because there is no font for it
	EEmojiStyle style = static_cast<EEmojiStyle>(mEmojiStyle->GetValue() - 1);
	if ((style != eEmojiText) || (copyPrefs->mEmojiStyle.GetValue().GetValue() != eEmojiColour) ||
		GetDisplay()->GetXFontManager()->HasColorEmoji())
		copyPrefs->mEmojiStyle.SetValue(style);
	
	return true;
}
