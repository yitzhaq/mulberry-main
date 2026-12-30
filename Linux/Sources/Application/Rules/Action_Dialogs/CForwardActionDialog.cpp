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


// Source for CForwardActionDialog class

#include "CForwardActionDialog.h"

#include "CIdentityPopup.h"
#include "CMulberryCommon.h"
#include "CPreferences.h"
#include "CPrefsEditHeadFoot.h"
#include "CTextField.h"

#include <JXDisplay.h>
#include <JXRadioGroup.h>
#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXTextCheckbox.h>
#include <JXTextRadioButton.h>
#include <JXUpRect.h>
#include <JXWindow.h>

#include <jXGlobals.h>

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// Default constructor
CForwardActionDialog::CForwardActionDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor)
{
	mTo = NULL;
	mCC = NULL;
	mBcc = NULL;
	mQuote = NULL;
	mTextBtn = NULL;
	mAttach = NULL;
	mIdentityGroup = NULL;
	mIdentityPopup = NULL;
	mCreateDraft = NULL;
	mCancelBtn = NULL;
	mOKBtn = NULL;
}

// Default destructor
CForwardActionDialog::~CForwardActionDialog()
{
}

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CForwardActionDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(380),JXWindow::ScaleLayout(310), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,380),JXWidget::ScaleLayoutSpan(0,310));
    assert( obj1 != NULL );

    JXStaticText* obj2 =
        new JXStaticText("To:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(17), JXWidget::ScaleLayoutSpan(15,35),JXWidget::ScaleLayoutSpan(17,20));
    assert( obj2 != NULL );

    mTo =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(55),JXWidget::ScaleLayout(15), JXWidget::ScaleLayoutSpan(55,300),JXWidget::ScaleLayoutSpan(15,20));
    assert( mTo != NULL );

    JXStaticText* obj3 =
        new JXStaticText("Cc:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(42), JXWidget::ScaleLayoutSpan(15,35),JXWidget::ScaleLayoutSpan(42,20));
    assert( obj3 != NULL );

    mCC =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(55),JXWidget::ScaleLayout(40), JXWidget::ScaleLayoutSpan(55,300),JXWidget::ScaleLayoutSpan(40,20));
    assert( mCC != NULL );

    JXStaticText* obj4 =
        new JXStaticText("Bcc:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(67), JXWidget::ScaleLayoutSpan(15,35),JXWidget::ScaleLayoutSpan(67,20));
    assert( obj4 != NULL );

    mBcc =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(55),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(55,300),JXWidget::ScaleLayoutSpan(65,20));
    assert( mBcc != NULL );

    mQuote =
        new JXTextCheckbox("Quote original Message", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(95), JXWidget::ScaleLayoutSpan(10,170),JXWidget::ScaleLayoutSpan(95,20));
    assert( mQuote != NULL );

    mTextBtn =
        new JXTextButton("Forward Text...", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(140), JXWidget::ScaleLayoutSpan(10,110),JXWidget::ScaleLayoutSpan(140,25));
    assert( mTextBtn != NULL );

    mAttach =
        new JXTextCheckbox("Attach original Message", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(115), JXWidget::ScaleLayoutSpan(10,170),JXWidget::ScaleLayoutSpan(115,20));
    assert( mAttach != NULL );

    mIdentityGroup =
        new JXRadioGroup(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(175), JXWidget::ScaleLayoutSpan(10,360),JXWidget::ScaleLayoutSpan(175,55));
    assert( mIdentityGroup != NULL );

    JXTextRadioButton* obj5 =
        new JXTextRadioButton(1, "Use Standard Identity", mIdentityGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(175,5), JXWidget::ScaleLayoutSpan(20,170),JXWidget::ScaleLayoutSpan(180,20));
    assert( obj5 != NULL );

    JXTextRadioButton* obj6 =
        new JXTextRadioButton(2, "Use Identity:", mIdentityGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(175,25), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(200,20));
    assert( obj6 != NULL );

    mIdentityPopup =
        new CIdentityPopup("",mIdentityGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,105),JXWidget::ScaleLayoutSpan(175,25), JXWidget::ScaleLayoutSpan(115,200),JXWidget::ScaleLayoutSpan(200,20));
    assert( mIdentityPopup != NULL );

    mCreateDraft =
        new JXTextCheckbox("Create Draft instead of Sending", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(240), JXWidget::ScaleLayoutSpan(10,210),JXWidget::ScaleLayoutSpan(240,20));
    assert( mCreateDraft != NULL );

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(200),JXWidget::ScaleLayout(275), JXWidget::ScaleLayoutSpan(200,70),JXWidget::ScaleLayoutSpan(275,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

    mOKBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(290),JXWidget::ScaleLayout(275), JXWidget::ScaleLayoutSpan(290,70),JXWidget::ScaleLayoutSpan(275,25));
    assert( mOKBtn != NULL );
    mOKBtn->SetShortcuts("^M");

// end JXLayout

	mIdentityPopup->Reset(CPreferences::sPrefs->mIdentities.GetValue());

	window->SetTitle("Forward Action Options");
	SetButtons(mOKBtn, mCancelBtn);

	ListenTo(mTextBtn);
	ListenTo(mIdentityGroup);
	ListenTo(mIdentityPopup);
}

void CForwardActionDialog::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXButton::kPushed))
	{
		if (sender == mTextBtn)
		{
			SetText();
			return;
		}
	}
	else if (message.Is(JXRadioGroup::kSelectionChanged))
	{
		if (sender == mIdentityGroup)
		{
			const JXRadioGroup::SelectionChanged* radio_sel = dynamic_cast<const JXRadioGroup::SelectionChanged*>(&message);
			if (!radio_sel) return;
			JIndex index = radio_sel->GetID();
			if (index == 1)
				mIdentityPopup->Deactivate();
			else
				mIdentityPopup->Activate();
			return;
		}
	}
	else if (message.Is(JXMenu::kItemSelected))
	{
		if (sender == mIdentityPopup)
		{
			const JXMenu::ItemSelected* menu_sel = dynamic_cast<const JXMenu::ItemSelected*>(&message);
			if (!menu_sel) return;
			JIndex item = menu_sel->GetIndex();
			switch(item)
			{
			// New identity wanted
			case eIdentityPopup_New:
				mIdentityPopup->DoNewIdentity(CPreferences::sPrefs);
				break;
			
			// New identity wanted
			case eIdentityPopup_Edit:
				mIdentityPopup->DoEditIdentity(CPreferences::sPrefs);
				break;
			
			// Delete existing identity
			case eIdentityPopup_Delete:
				mIdentityPopup->DoDeleteIdentity(CPreferences::sPrefs);
				break;
			
			// Select an identity
			default:
				mCurrentIdentity = CPreferences::sPrefs->mIdentities.Value()[item - mIdentityPopup->FirstIndex()].GetIdentity();
				break;
			}

			return;
		}
	}

	CDialogDirector::Receive(sender, message);
}

// Set the details
void CForwardActionDialog::SetDetails(CActionItem::CActionForward& details)
{
	mTo->SetText(details.Addrs().mTo);

	mCC->SetText(details.Addrs().mCC);

	mBcc->SetText(details.Addrs().mBcc);

	mQuote->SetState(JBoolean(details.Quote()));

	mAttach->SetState(JBoolean(details.Attach()));

	mText = details.GetText();

	mIdentityGroup->SelectItem(details.UseTiedIdentity() ? 1 : 2);
	if (details.UseTiedIdentity())
		mIdentityPopup->Deactivate();
	
	mCurrentIdentity = details.GetIdentity();
	mIdentityPopup->SetIdentity(CPreferences::sPrefs, mCurrentIdentity);

	// Use what is shown if the identity no longer exists
	mCurrentIdentity = mIdentityPopup->GetIdentity(CPreferences::sPrefs).GetIdentity();

	mCreateDraft->SetState(JBoolean(details.CreateDraft()));
}

// Get the details
void CForwardActionDialog::GetDetails(CActionItem::CActionForward& details)
{
	details.Addrs().mTo = mTo->GetText();

	details.Addrs().mCC = mCC->GetText();

	details.Addrs().mBcc = mBcc->GetText();

	details.SetQuote(mQuote->IsChecked());

	details.SetAttach(mAttach->IsChecked());

	details.SetText(mText);

	details.SetTiedIdentity(mIdentityGroup->GetSelectedItem() == 1);

	details.SetIdentity(mCurrentIdentity);

	details.SetCreateDraft(mCreateDraft->IsChecked());
}

// Called during idle
void CForwardActionDialog::SetText()
{
	cdstring title("Set Forward Text");
	CPrefsEditHeadFoot::PoseDialog(mText, title, CPreferences::sPrefs, false);
}

bool CForwardActionDialog::PoseDialog(CActionItem::CActionForward& details)
{
	bool result = false;

	// Create the dialog
	CForwardActionDialog* dlog = new CForwardActionDialog(JXGetApplication());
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
