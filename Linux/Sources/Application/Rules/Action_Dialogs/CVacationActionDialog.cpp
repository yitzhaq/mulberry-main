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


// Source for CVacationActionDialog class

#include "CVacationActionDialog.h"

#include "CMulberryCommon.h"
#include "CPreferences.h"
#include "CPrefsEditHeadFoot.h"
#include "CTextDisplay.h"
#include "CTextField.h"

#include <JXDisplay.h>
#include <JXInputField.h>
#include <JXIntegerInput.h>
#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXUpRect.h>
#include <JXWindow.h>
#include "CInputField.h"

#include <jXGlobals.h>

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// Default constructor
CVacationActionDialog::CVacationActionDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor)
{
	mDays = NULL;
	mSubject = NULL;
	mTextBtn = NULL;
	mCancelBtn = NULL;
	mOKBtn = NULL;
	mAddresses = NULL;
}

// Default destructor
CVacationActionDialog::~CVacationActionDialog()
{
}

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CVacationActionDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(390),JXWindow::ScaleLayout(310), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,390),JXWidget::ScaleLayoutSpan(0,310));
    assert( obj1 != NULL );

    JXStaticText* obj2 =
        new JXStaticText("On Vacation for:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(17), JXWidget::ScaleLayoutSpan(15,105),JXWidget::ScaleLayoutSpan(17,20));
    assert( obj2 != NULL );

    mDays =
        new CInputField<JXIntegerInput>(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(135),JXWidget::ScaleLayout(15), JXWidget::ScaleLayoutSpan(135,40),JXWidget::ScaleLayoutSpan(15,20));
    assert( mDays != NULL );

    JXStaticText* obj3 =
        new JXStaticText("Subject:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(52), JXWidget::ScaleLayoutSpan(15,55),JXWidget::ScaleLayoutSpan(52,20));
    assert( obj3 != NULL );

    mSubject =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(75),JXWidget::ScaleLayout(50), JXWidget::ScaleLayoutSpan(75,280),JXWidget::ScaleLayoutSpan(50,20));
    assert( mSubject != NULL );

    mTextBtn =
        new JXTextButton("Vacation Text...", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(90), JXWidget::ScaleLayoutSpan(10,110),JXWidget::ScaleLayoutSpan(90,25));
    assert( mTextBtn != NULL );

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(210),JXWidget::ScaleLayout(275), JXWidget::ScaleLayoutSpan(210,70),JXWidget::ScaleLayoutSpan(275,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

    mOKBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(300),JXWidget::ScaleLayout(275), JXWidget::ScaleLayoutSpan(300,70),JXWidget::ScaleLayoutSpan(275,25));
    assert( mOKBtn != NULL );
    mOKBtn->SetShortcuts("^M");

    JXStaticText* obj4 =
        new JXStaticText("days", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(180),JXWidget::ScaleLayout(17), JXWidget::ScaleLayoutSpan(180,45),JXWidget::ScaleLayoutSpan(17,20));
    assert( obj4 != NULL );

    mAddresses =
        new CTextDisplay(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(150), JXWidget::ScaleLayoutSpan(10,370),JXWidget::ScaleLayoutSpan(150,90));
    assert( mAddresses != NULL );

    JXUpRect* obj5 =
        new JXUpRect(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(130), JXWidget::ScaleLayoutSpan(10,370),JXWidget::ScaleLayoutSpan(130,25));
    assert( obj5 != NULL );

    JXStaticText* obj6 =
        new JXStaticText("Additional Addresses to Count as Mine", obj5,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,75),JXWidget::ScaleLayoutSpan(130,5), JXWidget::ScaleLayoutSpan(85,225),JXWidget::ScaleLayoutSpan(135,20));
    assert( obj6 != NULL );

// end JXLayout

	window->SetTitle("Vacation Action Options");
	SetButtons(mOKBtn, mCancelBtn);

	ListenTo(mTextBtn);
}

void CVacationActionDialog::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXButton::kPushed))
	{
		if (sender == mTextBtn)
		{
			SetText();
			return;
		}
	}

	CDialogDirector::Receive(sender, message);
}

// Set the details
void CVacationActionDialog::SetDetails(CActionItem::CActionVacation& details)
{
	mDays->SetText(cdstring(details.GetDays()));

	mSubject->SetText(details.GetSubject());

	mText = details.GetText();

	cdstring addrs;
	for(unsigned long i = 0; i < details.GetAddresses().size(); i++)
	{
		addrs += details.GetAddresses()[i];
		addrs += '\n';
	}
	mAddresses->SetText(addrs);
}

// Get the details
void CVacationActionDialog::GetDetails(CActionItem::CActionVacation& details)
{
	details.SetDays(::atoi(mDays->GetText()));

	details.SetSubject(mSubject->GetText());

	details.SetText(mText);

	// Copy handle to text with null terminator
	cdstring text(mAddresses->GetText());

	char* s = ::strtok(text.c_str_mod(), "\n");
	cdstrvect accumulate;
	while(s)
	{
		cdstring copyStr(s);
		accumulate.push_back(copyStr);

		s = ::strtok(NULL, "\n");
	}
	details.SetAddresses(accumulate);
}

// Called during idle
void CVacationActionDialog::SetText()
{
	cdstring title("Set Vacation Text");
	CPrefsEditHeadFoot::PoseDialog(mText, title, CPreferences::sPrefs, false);
}

bool CVacationActionDialog::PoseDialog(CActionItem::CActionVacation& details)
{
	bool result = false;

	// Create the dialog
	CVacationActionDialog* dlog = new CVacationActionDialog(JXGetApplication());
	dlog->OnCreate();
	dlog->SetDetails(details);

	// Test for OK
	if (dlog->DoModal(false) == kDialogClosed_OK)
	{
		dlog->GetDetails(details);
		result = true;
		dlog->Close();
	}

	return result;
}
