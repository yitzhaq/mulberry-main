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


// Source for CPrefsDisplayLabel class

#include "CPrefsDisplayLabel.h"

#include "CIMAPLabelsDialog.h"
#include "CPreferences.h"
#include "CPreferencesDialog.h"
#include "CTextField.h"

#include "JXColorButton.h"

#include <JXEngravedRect.h>
#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXTextCheckbox.h>

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// Default constructor
CPrefsDisplayLabel::CPrefsDisplayLabel(JXContainer* enclosure,
								const HSizingOption hSizing, 
								const VSizingOption vSizing,
								const JCoordinate x, const JCoordinate y,
								const JCoordinate w, const JCoordinate h) 
	: CPrefsDisplayPanel(enclosure, hSizing, vSizing, x, y, w, h)
{
	mIMAPLabelsBtn = NULL;

	// Label style controls are built later in OnCreate
	for(size_t i = 0; i < NMessage::eMaxLabels; i++)
	{
		mLabels[i].mColor = NULL;
		mLabels[i].mUseColor = NULL;
		mLabels[i].mBkgColor = NULL;
		mLabels[i].mUseBkgColor = NULL;
		mLabels[i].mBold = NULL;
		mLabels[i].mItalic = NULL;
		mLabels[i].mStrike = NULL;
		mLabels[i].mUnderline = NULL;
		mLabels[i].mName = NULL;
	}
}

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CPrefsDisplayLabel::OnCreate()
{
// begin JXLayout1

    JXStaticText* obj1 =
        new JXStaticText("Label:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(5,75),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj1 != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Use Colour:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(98),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(98,75),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj2 != NULL );

    JXStaticText* obj3 =
        new JXStaticText("Use Bkgnd:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(168),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(168,70),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj3 != NULL );

    JXStaticText* obj4 =
        new JXStaticText("Bold", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(236),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(236,35),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj4 != NULL );

    JXStaticText* obj5 =
        new JXStaticText("Italic", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(271),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(271,35),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj5 != NULL );

    JXStaticText* obj6 =
        new JXStaticText("Strike", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(303),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(303,40),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj6 != NULL );

    JXStaticText* obj7 =
        new JXStaticText("Under", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(339),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(339,41),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj7 != NULL );

    mLabels[0].mName =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(5,100),JXWidget::ScaleLayoutSpan(35,20));
    assert( mLabels[0].mName != NULL );

    mLabels[0].mUseColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(108),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(108,20),JXWidget::ScaleLayoutSpan(35,20));
    assert( mLabels[0].mUseColor != NULL );

    mLabels[0].mColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(128),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(128,40),JXWidget::ScaleLayoutSpan(35,20));
    assert( mLabels[0].mColor != NULL );

    mLabels[0].mUseBkgColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(173),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(173,20),JXWidget::ScaleLayoutSpan(35,20));
    assert( mLabels[0].mUseBkgColor != NULL );

    mLabels[0].mBkgColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(193),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(193,40),JXWidget::ScaleLayoutSpan(35,20));
    assert( mLabels[0].mBkgColor != NULL );

    mLabels[0].mBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(241),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(241,20),JXWidget::ScaleLayoutSpan(35,20));
    assert( mLabels[0].mBold != NULL );

    mLabels[0].mItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(276),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(276,20),JXWidget::ScaleLayoutSpan(35,20));
    assert( mLabels[0].mItalic != NULL );

    mLabels[0].mStrike =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(311),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(311,20),JXWidget::ScaleLayoutSpan(35,20));
    assert( mLabels[0].mStrike != NULL );

    mLabels[0].mUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(348),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(348,20),JXWidget::ScaleLayoutSpan(35,20));
    assert( mLabels[0].mUnderline != NULL );

    mLabels[1].mName =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(5,100),JXWidget::ScaleLayoutSpan(65,20));
    assert( mLabels[1].mName != NULL );

    mLabels[1].mUseColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(108),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(108,20),JXWidget::ScaleLayoutSpan(65,20));
    assert( mLabels[1].mUseColor != NULL );

    mLabels[1].mColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(128),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(128,40),JXWidget::ScaleLayoutSpan(65,20));
    assert( mLabels[1].mColor != NULL );

    mLabels[1].mUseBkgColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(173),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(173,20),JXWidget::ScaleLayoutSpan(65,20));
    assert( mLabels[1].mUseBkgColor != NULL );

    mLabels[1].mBkgColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(193),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(193,40),JXWidget::ScaleLayoutSpan(65,20));
    assert( mLabels[1].mBkgColor != NULL );

    mLabels[1].mBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(241),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(241,20),JXWidget::ScaleLayoutSpan(65,20));
    assert( mLabels[1].mBold != NULL );

    mLabels[1].mItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(276),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(276,20),JXWidget::ScaleLayoutSpan(65,20));
    assert( mLabels[1].mItalic != NULL );

    mLabels[1].mStrike =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(311),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(311,20),JXWidget::ScaleLayoutSpan(65,20));
    assert( mLabels[1].mStrike != NULL );

    mLabels[1].mUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(348),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(348,20),JXWidget::ScaleLayoutSpan(65,20));
    assert( mLabels[1].mUnderline != NULL );

    mLabels[2].mName =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(5,100),JXWidget::ScaleLayoutSpan(95,20));
    assert( mLabels[2].mName != NULL );

    mLabels[2].mUseColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(108),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(108,20),JXWidget::ScaleLayoutSpan(95,20));
    assert( mLabels[2].mUseColor != NULL );

    mLabels[2].mColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(128),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(128,40),JXWidget::ScaleLayoutSpan(95,20));
    assert( mLabels[2].mColor != NULL );

    mLabels[2].mUseBkgColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(173),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(173,20),JXWidget::ScaleLayoutSpan(95,20));
    assert( mLabels[2].mUseBkgColor != NULL );

    mLabels[2].mBkgColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(193),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(193,40),JXWidget::ScaleLayoutSpan(95,20));
    assert( mLabels[2].mBkgColor != NULL );

    mLabels[2].mBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(241),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(241,20),JXWidget::ScaleLayoutSpan(95,20));
    assert( mLabels[2].mBold != NULL );

    mLabels[2].mItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(276),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(276,20),JXWidget::ScaleLayoutSpan(95,20));
    assert( mLabels[2].mItalic != NULL );

    mLabels[2].mStrike =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(311),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(311,20),JXWidget::ScaleLayoutSpan(95,20));
    assert( mLabels[2].mStrike != NULL );

    mLabels[2].mUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(348),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(348,20),JXWidget::ScaleLayoutSpan(95,20));
    assert( mLabels[2].mUnderline != NULL );

    mLabels[3].mName =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(5,100),JXWidget::ScaleLayoutSpan(125,20));
    assert( mLabels[3].mName != NULL );

    mLabels[3].mUseColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(108),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(108,20),JXWidget::ScaleLayoutSpan(125,20));
    assert( mLabels[3].mUseColor != NULL );

    mLabels[3].mColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(128),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(128,40),JXWidget::ScaleLayoutSpan(125,20));
    assert( mLabels[3].mColor != NULL );

    mLabels[3].mUseBkgColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(173),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(173,20),JXWidget::ScaleLayoutSpan(125,20));
    assert( mLabels[3].mUseBkgColor != NULL );

    mLabels[3].mBkgColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(193),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(193,40),JXWidget::ScaleLayoutSpan(125,20));
    assert( mLabels[3].mBkgColor != NULL );

    mLabels[3].mBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(241),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(241,20),JXWidget::ScaleLayoutSpan(125,20));
    assert( mLabels[3].mBold != NULL );

    mLabels[3].mItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(276),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(276,20),JXWidget::ScaleLayoutSpan(125,20));
    assert( mLabels[3].mItalic != NULL );

    mLabels[3].mStrike =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(311),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(311,20),JXWidget::ScaleLayoutSpan(125,20));
    assert( mLabels[3].mStrike != NULL );

    mLabels[3].mUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(348),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(348,20),JXWidget::ScaleLayoutSpan(125,20));
    assert( mLabels[3].mUnderline != NULL );

    mLabels[4].mName =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(155), JXWidget::ScaleLayoutSpan(5,100),JXWidget::ScaleLayoutSpan(155,20));
    assert( mLabels[4].mName != NULL );

    mLabels[4].mUseColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(108),JXWidget::ScaleLayout(155), JXWidget::ScaleLayoutSpan(108,20),JXWidget::ScaleLayoutSpan(155,20));
    assert( mLabels[4].mUseColor != NULL );

    mLabels[4].mColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(128),JXWidget::ScaleLayout(155), JXWidget::ScaleLayoutSpan(128,40),JXWidget::ScaleLayoutSpan(155,20));
    assert( mLabels[4].mColor != NULL );

    mLabels[4].mUseBkgColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(173),JXWidget::ScaleLayout(155), JXWidget::ScaleLayoutSpan(173,20),JXWidget::ScaleLayoutSpan(155,20));
    assert( mLabels[4].mUseBkgColor != NULL );

    mLabels[4].mBkgColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(193),JXWidget::ScaleLayout(155), JXWidget::ScaleLayoutSpan(193,40),JXWidget::ScaleLayoutSpan(155,20));
    assert( mLabels[4].mBkgColor != NULL );

    mLabels[4].mBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(241),JXWidget::ScaleLayout(155), JXWidget::ScaleLayoutSpan(241,20),JXWidget::ScaleLayoutSpan(155,20));
    assert( mLabels[4].mBold != NULL );

    mLabels[4].mItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(276),JXWidget::ScaleLayout(155), JXWidget::ScaleLayoutSpan(276,20),JXWidget::ScaleLayoutSpan(155,20));
    assert( mLabels[4].mItalic != NULL );

    mLabels[4].mStrike =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(311),JXWidget::ScaleLayout(155), JXWidget::ScaleLayoutSpan(311,20),JXWidget::ScaleLayoutSpan(155,20));
    assert( mLabels[4].mStrike != NULL );

    mLabels[4].mUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(348),JXWidget::ScaleLayout(155), JXWidget::ScaleLayoutSpan(348,20),JXWidget::ScaleLayoutSpan(155,20));
    assert( mLabels[4].mUnderline != NULL );

    mLabels[5].mName =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(5,100),JXWidget::ScaleLayoutSpan(185,20));
    assert( mLabels[5].mName != NULL );

    mLabels[5].mUseColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(108),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(108,20),JXWidget::ScaleLayoutSpan(185,20));
    assert( mLabels[5].mUseColor != NULL );

    mLabels[5].mColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(128),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(128,40),JXWidget::ScaleLayoutSpan(185,20));
    assert( mLabels[5].mColor != NULL );

    mLabels[5].mUseBkgColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(173),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(173,20),JXWidget::ScaleLayoutSpan(185,20));
    assert( mLabels[5].mUseBkgColor != NULL );

    mLabels[5].mBkgColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(193),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(193,40),JXWidget::ScaleLayoutSpan(185,20));
    assert( mLabels[5].mBkgColor != NULL );

    mLabels[5].mBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(241),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(241,20),JXWidget::ScaleLayoutSpan(185,20));
    assert( mLabels[5].mBold != NULL );

    mLabels[5].mItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(276),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(276,20),JXWidget::ScaleLayoutSpan(185,20));
    assert( mLabels[5].mItalic != NULL );

    mLabels[5].mStrike =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(311),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(311,20),JXWidget::ScaleLayoutSpan(185,20));
    assert( mLabels[5].mStrike != NULL );

    mLabels[5].mUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(348),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(348,20),JXWidget::ScaleLayoutSpan(185,20));
    assert( mLabels[5].mUnderline != NULL );

    mLabels[6].mName =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(5,100),JXWidget::ScaleLayoutSpan(215,20));
    assert( mLabels[6].mName != NULL );

    mLabels[6].mUseColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(108),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(108,20),JXWidget::ScaleLayoutSpan(215,20));
    assert( mLabels[6].mUseColor != NULL );

    mLabels[6].mColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(128),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(128,40),JXWidget::ScaleLayoutSpan(215,20));
    assert( mLabels[6].mColor != NULL );

    mLabels[6].mUseBkgColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(173),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(173,20),JXWidget::ScaleLayoutSpan(215,20));
    assert( mLabels[6].mUseBkgColor != NULL );

    mLabels[6].mBkgColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(193),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(193,40),JXWidget::ScaleLayoutSpan(215,20));
    assert( mLabels[6].mBkgColor != NULL );

    mLabels[6].mBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(241),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(241,20),JXWidget::ScaleLayoutSpan(215,20));
    assert( mLabels[6].mBold != NULL );

    mLabels[6].mItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(276),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(276,20),JXWidget::ScaleLayoutSpan(215,20));
    assert( mLabels[6].mItalic != NULL );

    mLabels[6].mStrike =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(311),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(311,20),JXWidget::ScaleLayoutSpan(215,20));
    assert( mLabels[6].mStrike != NULL );

    mLabels[6].mUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(348),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(348,20),JXWidget::ScaleLayoutSpan(215,20));
    assert( mLabels[6].mUnderline != NULL );

    mLabels[7].mName =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(5,100),JXWidget::ScaleLayoutSpan(245,20));
    assert( mLabels[7].mName != NULL );

    mLabels[7].mUseColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(108),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(108,20),JXWidget::ScaleLayoutSpan(245,20));
    assert( mLabels[7].mUseColor != NULL );

    mLabels[7].mColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(128),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(128,40),JXWidget::ScaleLayoutSpan(245,20));
    assert( mLabels[7].mColor != NULL );

    mLabels[7].mUseBkgColor =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(173),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(173,20),JXWidget::ScaleLayoutSpan(245,20));
    assert( mLabels[7].mUseBkgColor != NULL );

    mLabels[7].mBkgColor =
        new JXColorButton(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(193),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(193,40),JXWidget::ScaleLayoutSpan(245,20));
    assert( mLabels[7].mBkgColor != NULL );

    mLabels[7].mBold =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(241),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(241,20),JXWidget::ScaleLayoutSpan(245,20));
    assert( mLabels[7].mBold != NULL );

    mLabels[7].mItalic =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(276),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(276,20),JXWidget::ScaleLayoutSpan(245,20));
    assert( mLabels[7].mItalic != NULL );

    mLabels[7].mStrike =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(311),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(311,20),JXWidget::ScaleLayoutSpan(245,20));
    assert( mLabels[7].mStrike != NULL );

    mLabels[7].mUnderline =
        new JXTextCheckbox("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(348),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(348,20),JXWidget::ScaleLayoutSpan(245,20));
    assert( mLabels[7].mUnderline != NULL );

// end JXLayout1
// begin JXLayout2

    mIMAPLabelsBtn =
        new JXTextButton("Set IMAP Label Names", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(275), JXWidget::ScaleLayoutSpan(20,155),JXWidget::ScaleLayoutSpan(275,25));
    assert( mIMAPLabelsBtn != NULL );

// end JXLayout2

	// Get controls

	for(size_t i = 0; i < NMessage::eMaxLabels; i++)
	{
		mLabels[i].mColor->SetDirector(CPreferencesDialog::sPrefsDlog);
		mLabels[i].mBkgColor->SetDirector(CPreferencesDialog::sPrefsDlog);

		// Start listening
		ListenTo(mLabels[i].mUseColor);
		ListenTo(mLabels[i].mUseBkgColor);
	}
	
	ListenTo(mIMAPLabelsBtn);
}

// Handle buttons
void CPrefsDisplayLabel::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXCheckbox::kPushed))
	{
		// Enable/disable colour buttons
		for(size_t i = 0; i < NMessage::eMaxLabels; i++)
		{
			if (sender == mLabels[i].mUseColor)
			{
				OnUseColor(i);
				return;
			}
			else if (sender == mLabels[i].mUseBkgColor)
			{
				OnUseBkgnd(i);
				return;
			}
		}
	}
	else if (message.Is(JXTextButton::kPushed))
	{
		if (sender == mIMAPLabelsBtn)
		{
			OnIMAPLabels();
			return;
		}
	}
	
	CPrefsDisplayPanel::Receive(sender, message);
}

// Set prefs
void CPrefsDisplayLabel::SetData(void* data)
{
	CPreferences* copyPrefs = (CPreferences*) data;

	// Copy info
	mIMAPLabels.clear();
	for(size_t i = 0; i < NMessage::eMaxLabels; i++)
	{
		SetStyle(mLabels[i], *copyPrefs->mLabels.GetValue()[i]);
		mIMAPLabels.push_back(copyPrefs->mIMAPLabels.GetValue()[i]);
	}
}

// Force update of prefs
bool CPrefsDisplayLabel::UpdateData(void* data)
{
	CPreferences* copyPrefs = (CPreferences*) data;

	SStyleTraits2 traits;

	// Copy info from panel into prefs
	for(size_t i = 0; i < NMessage::eMaxLabels; i++)
	{
		*copyPrefs->mLabels.Value()[i] = GetStyle(mLabels[i], traits);
		copyPrefs->mIMAPLabels.Value()[i] = mIMAPLabels[i];
	}

	return true;
}

void CPrefsDisplayLabel::OnUseColor(JIndex nID)
{
	if (mLabels[nID].mUseColor->IsChecked())
		mLabels[nID].mColor->Activate();
	else
		mLabels[nID].mColor->Deactivate();
}

void CPrefsDisplayLabel::OnUseBkgnd(JIndex nID)
{
	if (mLabels[nID].mUseBkgColor->IsChecked())
		mLabels[nID].mBkgColor->Activate();
	else
		mLabels[nID].mBkgColor->Deactivate();
}


// Set IMAP labels
void CPrefsDisplayLabel::OnIMAPLabels()
{
	// Get current names
	cdstrvect names;
	for(size_t i = 0; i < NMessage::eMaxLabels; i++)
	{
		names.push_back(mLabels[i].mName->GetText());
	}
	
	CIMAPLabelsDialog::PoseDialog(names, mIMAPLabels);
}
