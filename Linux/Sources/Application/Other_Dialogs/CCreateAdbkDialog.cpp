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


// Source for CCreateAdbkDialog class

#include "CCreateAdbkDialog.h"

#include "CAdminLock.h"
#include "CAdbkProtocol.h"
#include "CAddressBookManager.h"
#include "CMulberryCommon.h"
#include "CPreferences.h"
#include "CTextField.h"

#include "TPopupMenu.h"

#include <JXWindow.h>
#include <JXUpRect.h>
#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXTextRadioButton.h>
#include <JXRadioGroup.h>
#include <JXTextCheckbox.h>

#include <jXGlobals.h>

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// Default constructor
CCreateAdbkDialog::CCreateAdbkDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor)
{
	mDirectoryGroup = NULL;
	mMkAdbk = NULL;
	mMkCol = NULL;
	mAdbkName = NULL;
	mWhichPath = NULL;
	mFullPath = NULL;
	mUseDirectory = NULL;
	mInHierarchy = NULL;
	mAccount = NULL;
	mAccountPopup = NULL;
	mOpenOnStartup = NULL;
	mUseNicknames = NULL;
	mUseSearch = NULL;
	mOKBtn = NULL;
	mCancelBtn = NULL;
}

// Default destructor
CCreateAdbkDialog::~CCreateAdbkDialog()
{
}

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CCreateAdbkDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(435),JXWindow::ScaleLayout(345), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,435),JXWidget::ScaleLayoutSpan(0,345));
    assert( obj1 != NULL );

    mDirectoryGroup =
        new JXRadioGroup(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(10,415),JXWidget::ScaleLayoutSpan(10,50));
    assert( mDirectoryGroup != NULL );

    mMkAdbk =
        new JXTextRadioButton(1, "Create an Address Book", mDirectoryGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,5),JXWidget::ScaleLayoutSpan(10,5), JXWidget::ScaleLayoutSpan(15,250),JXWidget::ScaleLayoutSpan(15,20));
    assert( mMkAdbk != NULL );

    mMkCol =
        new JXTextRadioButton(2, "Create an Address Book Hierarchy", mDirectoryGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,5),JXWidget::ScaleLayoutSpan(10,25), JXWidget::ScaleLayoutSpan(15,250),JXWidget::ScaleLayoutSpan(35,20));
    assert( mMkCol != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Name:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(15,350),JXWidget::ScaleLayoutSpan(65,20));
    assert( obj2 != NULL );

    mAdbkName =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(85), JXWidget::ScaleLayoutSpan(20,390),JXWidget::ScaleLayoutSpan(85,20));
    assert( mAdbkName != NULL );

    mWhichPath =
        new JXRadioGroup(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(115), JXWidget::ScaleLayoutSpan(10,415),JXWidget::ScaleLayoutSpan(115,80));
    assert( mWhichPath != NULL );

    mFullPath =
        new JXTextRadioButton(eFullPathname, "Full Pathname", mWhichPath,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,5),JXWidget::ScaleLayoutSpan(115,5), JXWidget::ScaleLayoutSpan(15,140),JXWidget::ScaleLayoutSpan(120,20));
    assert( mFullPath != NULL );

    mUseDirectory =
        new JXTextRadioButton(eInHierarchy, "Create In Hierarchy:", mWhichPath,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,5),JXWidget::ScaleLayoutSpan(115,25), JXWidget::ScaleLayoutSpan(15,140),JXWidget::ScaleLayoutSpan(140,20));
    assert( mUseDirectory != NULL );

    mInHierarchy =
        new CTextInputField(mWhichPath,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,30),JXWidget::ScaleLayoutSpan(115,50), JXWidget::ScaleLayoutSpan(40,370),JXWidget::ScaleLayoutSpan(165,20));
    assert( mInHierarchy != NULL );

    JXStaticText* obj3 =
        new JXStaticText("In Account:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(212), JXWidget::ScaleLayoutSpan(15,80),JXWidget::ScaleLayoutSpan(212,20));
    assert( obj3 != NULL );

    mAccount =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(100),JXWidget::ScaleLayout(210), JXWidget::ScaleLayoutSpan(100,310),JXWidget::ScaleLayoutSpan(210,20));
    assert( mAccount != NULL );

    mAccountPopup =
        new HPopupMenu("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(100),JXWidget::ScaleLayout(210), JXWidget::ScaleLayoutSpan(100,250),JXWidget::ScaleLayoutSpan(210,25));
    assert( mAccountPopup != NULL );

    mOpenOnStartup =
        new JXTextCheckbox("Open on Startup", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(15,190),JXWidget::ScaleLayoutSpan(245,20));
    assert( mOpenOnStartup != NULL );

    mUseNicknames =
        new JXTextCheckbox("Use for Nicknames", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(270), JXWidget::ScaleLayoutSpan(15,190),JXWidget::ScaleLayoutSpan(270,20));
    assert( mUseNicknames != NULL );

    mUseSearch =
        new JXTextCheckbox("Use for Searching", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(295), JXWidget::ScaleLayoutSpan(15,190),JXWidget::ScaleLayoutSpan(295,20));
    assert( mUseSearch != NULL );

    mOKBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(345),JXWidget::ScaleLayout(310), JXWidget::ScaleLayoutSpan(345,70),JXWidget::ScaleLayoutSpan(310,25));
    assert( mOKBtn != NULL );
    mOKBtn->SetShortcuts("^M");

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(255),JXWidget::ScaleLayout(310), JXWidget::ScaleLayoutSpan(255,70),JXWidget::ScaleLayoutSpan(310,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

// end JXLayout

	window->SetTitle("Create Address Book");
	SetButtons(mOKBtn, mCancelBtn);

	mInHierarchy->Deactivate();
	mAccount->Deactivate();

	InitAccountMenu();
	ListenTo(mAccountPopup);

}

void CCreateAdbkDialog::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXRadioGroup::kSelectionChanged))
	{
		const JXRadioGroup::SelectionChanged* info =
			dynamic_cast<const JXRadioGroup::SelectionChanged*>(&message);
		assert(info != NULL);
		if (sender == mWhichPath)
		{
			mInHierarchy->SetActive(info->GetID() == eInHierarchy);
		}
		else if (sender == mDirectoryGroup)
		{
			mOpenOnStartup->SetActive(info->GetID() == 1);
			mUseNicknames->SetActive(info->GetID() == 1);
			mUseSearch->SetActive(info->GetID() == 1);
		}
		return;
	}

	CDialogDirector::Receive(sender, message);
}

// Called during idle
void CCreateAdbkDialog::InitAccountMenu(void)
{
	// Delete previous items
	mAccountPopup->RemoveAllItems();

	JIndex menu_pos = 1;
	if (!CAdminLock::sAdminLock.mNoLocalAdbks)
	{
		mAccountPopup->AppendItem(CPreferences::sPrefs->mLocalAdbkAccount.GetValue().GetName(), kFalse, kTrue);
		menu_pos++;
	}
	
	// Add each adbk account (only IMSP/ACAP)
	for(CAddressAccountList::const_iterator iter = CPreferences::sPrefs->mAddressAccounts.GetValue().begin();
			iter != CPreferences::sPrefs->mAddressAccounts.GetValue().end(); iter++)
	{
		// Only if IMSP/ACAP
		if (((*iter)->GetServerType() != CINETAccount::eIMSP) &&
			((*iter)->GetServerType() != CINETAccount::eACAP) &&
					((*iter)->GetServerType() != CINETAccount::eCardDAVAdbk))
			continue;

		// Add to menu
		mAccountPopup->AppendItem((*iter)->GetName(), kFalse, kTrue);
		
		// Disable if not logged in
		if (!CAddressBookManager::sAddressBookManager->GetProtocol((*iter)->GetName())->IsLoggedOn())
			mAccountPopup->DisableItem(menu_pos);
		
		// Update menu id here after we have added an actual item
		menu_pos++;
	}

	mAccountPopup->SetToPopupChoice(kTrue, 1);
}

// Set the details
void CCreateAdbkDialog::SetDetails(SCreateAdbk* create)
{
	// If no account use the popup
	if (create->account.empty())
	{
		mAccount->Hide();
	}
	else
	{
		mAccountPopup->Hide();
		mAccount->SetText(create->account);
	}

	mInHierarchy->SetText(create->parent);

	mOpenOnStartup->SetState(JBoolean(create->open_on_startup));
	mUseNicknames->SetState(JBoolean(create->use_nicknames));
	mUseSearch->SetState(JBoolean(create->use_search));
	
	mWhichPath->SelectItem((create->use_wd && !create->parent.empty()) ? eInHierarchy : eFullPathname);

	if (create->parent.empty())
	{
		mUseDirectory->Deactivate();
		mInHierarchy->Deactivate();
	}
}

// Get the details
void CCreateAdbkDialog::GetDetails(SCreateAdbk* result)
{
	result->directory = (mDirectoryGroup->GetSelectedItem() == 2);
	result->name = mAdbkName->GetText();

	result->use_wd = (mWhichPath->GetSelectedItem() != eFullPathname);

	result->open_on_startup = mOpenOnStartup->IsChecked();
	result->use_nicknames = mUseNicknames->IsChecked();
	result->use_search = mUseSearch->IsChecked();

	// Get account if not specified
	if (result->account.empty())
		result->account = mAccountPopup->GetItemText(mAccountPopup->GetValue());
}

// Do the dialog
bool CCreateAdbkDialog::PoseDialog(SCreateAdbk* details)
{
	bool result = false;

	CCreateAdbkDialog* dlog = new CCreateAdbkDialog(JXGetApplication());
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
