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


// Source for CRejectActionDialog class

#include "CRejectActionDialog.h"

#include "CIdentityPopup.h"
#include "CMulberryCommon.h"
#include "CPreferences.h"
#include "CPrefsEditHeadFoot.h"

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
CRejectActionDialog::CRejectActionDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor)
{
	mReturnGroup = NULL;
	mIdentityGroup = NULL;
	mIdentityPopup = NULL;
	mCreateDraft = NULL;
	mCancelBtn = NULL;
	mOKBtn = NULL;
}

// Default destructor
CRejectActionDialog::~CRejectActionDialog()
{
}

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CRejectActionDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(380),JXWindow::ScaleLayout(220), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,380),JXWidget::ScaleLayoutSpan(0,220));
    assert( obj1 != NULL );

    mReturnGroup =
        new JXRadioGroup(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(15), JXWidget::ScaleLayoutSpan(10,360),JXWidget::ScaleLayoutSpan(15,55));
    assert( mReturnGroup != NULL );

    JXTextRadioButton* obj2 =
        new JXTextRadioButton(1, "Return Message Headers Only", mReturnGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(15,5), JXWidget::ScaleLayoutSpan(20,210),JXWidget::ScaleLayoutSpan(20,20));
    assert( obj2 != NULL );

    JXTextRadioButton* obj3 =
        new JXTextRadioButton(2, "Return Entire Message", mReturnGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(15,25), JXWidget::ScaleLayoutSpan(20,215),JXWidget::ScaleLayoutSpan(40,20));
    assert( obj3 != NULL );

    mIdentityGroup =
        new JXRadioGroup(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(85), JXWidget::ScaleLayoutSpan(10,360),JXWidget::ScaleLayoutSpan(85,55));
    assert( mIdentityGroup != NULL );

    JXTextRadioButton* obj4 =
        new JXTextRadioButton(1, "Use Standard Identity", mIdentityGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(85,5), JXWidget::ScaleLayoutSpan(20,170),JXWidget::ScaleLayoutSpan(90,20));
    assert( obj4 != NULL );

    JXTextRadioButton* obj5 =
        new JXTextRadioButton(2, "Use Identity:", mIdentityGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(85,25), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(110,20));
    assert( obj5 != NULL );

    mIdentityPopup =
        new CIdentityPopup("",mIdentityGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,105),JXWidget::ScaleLayoutSpan(85,25), JXWidget::ScaleLayoutSpan(115,200),JXWidget::ScaleLayoutSpan(110,20));
    assert( mIdentityPopup != NULL );

    mCreateDraft =
        new JXTextCheckbox("Create Draft instead of Sending", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(150), JXWidget::ScaleLayoutSpan(10,210),JXWidget::ScaleLayoutSpan(150,20));
    assert( mCreateDraft != NULL );

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(200),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(200,70),JXWidget::ScaleLayoutSpan(185,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

    mOKBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(290),JXWidget::ScaleLayout(185), JXWidget::ScaleLayoutSpan(290,70),JXWidget::ScaleLayoutSpan(185,25));
    assert( mOKBtn != NULL );
    mOKBtn->SetShortcuts("^M");

// end JXLayout

	mIdentityPopup->Reset(CPreferences::sPrefs->mIdentities.GetValue());

	window->SetTitle("Reject Action Options");
	SetButtons(mOKBtn, mCancelBtn);

	ListenTo(mIdentityGroup);
	ListenTo(mIdentityPopup);
}

// Handle OK button
void CRejectActionDialog::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXRadioGroup::kSelectionChanged))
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
void CRejectActionDialog::SetDetails(CActionItem::CActionReject& details)
{
	mReturnGroup->SelectItem(details.ReturnMessage() ? 2 : 1);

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
void CRejectActionDialog::GetDetails(CActionItem::CActionReject& details)
{
	details.SetReturnMessage(mReturnGroup->GetSelectedItem() == 2);

	details.SetTiedIdentity(mIdentityGroup->GetSelectedItem() == 1);

	details.SetIdentity(mCurrentIdentity);

	details.SetCreateDraft(mCreateDraft->IsChecked());
}

bool CRejectActionDialog::PoseDialog(CActionItem::CActionReject& details)
{
	bool result = false;

	// Create the dialog
	CRejectActionDialog* dlog = new CRejectActionDialog(JXGetApplication());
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
