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


// Source for CPrefsAccountExtras class

#include "CPrefsAccountExtras.h"

#include "CCalendarAccount.h"
#include "CIdentityPopup.h"
#include "CMailAccount.h"
#include "CMailboxPopup.h"
#include "CPreferencesDialog.h"

#include <JXDownRect.h>
#include <JXStaticText.h>
#include <JXTextCheckbox.h>

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CPrefsAccountExtras::OnCreate()
{
// begin JXLayout1

    JXDownRect* obj1 =
        new JXDownRect(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(15), JXWidget::ScaleLayoutSpan(10,340),JXWidget::ScaleLayoutSpan(15,77));
    assert( obj1 != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Account Identity:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(20,105),JXWidget::ScaleLayoutSpan(5,20));
    assert( obj2 != NULL );

    mTieIdentity =
        new JXTextCheckbox("Tie to Identity", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,15),JXWidget::ScaleLayoutSpan(15,10), JXWidget::ScaleLayoutSpan(25,105),JXWidget::ScaleLayoutSpan(25,20));
    assert( mTieIdentity != NULL );

    JXStaticText* obj3 =
        new JXStaticText("Identity:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,20),JXWidget::ScaleLayoutSpan(15,38), JXWidget::ScaleLayoutSpan(30,50),JXWidget::ScaleLayoutSpan(53,20));
    assert( obj3 != NULL );

    mIdentityPopup =
        new CIdentityPopup("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,75),JXWidget::ScaleLayoutSpan(15,35), JXWidget::ScaleLayoutSpan(85,200),JXWidget::ScaleLayoutSpan(50,20));
    assert( mIdentityPopup != NULL );

// end JXLayout1

	// Drafts mailbox
	JXDownRect* obj4 =
		new JXDownRect(this,
					JXWidget::kHElastic, JXWidget::kVElastic, ScaleLayout(10),ScaleLayout(102), ScaleLayoutSpan(10, 340),ScaleLayoutSpan(102, 52));
	assert( obj4 != NULL );

	JXStaticText* obj5 =
		new JXStaticText("Drafts Mailbox:", this,
					JXWidget::kHElastic, JXWidget::kVElastic, ScaleLayout(20),ScaleLayout(92), ScaleLayoutSpan(20, 100),ScaleLayoutSpan(92, 20));
	assert( obj5 != NULL );

	mDraftsPopup =
		new CMailboxPopup(false, obj4,
					JXWidget::kHElastic, JXWidget::kVElastic, ScaleLayout(15),ScaleLayout(15), ScaleLayoutSpan(15, 310),ScaleLayoutSpan(15, 25));
	assert( mDraftsPopup != NULL );

	// Junk mailbox
	JXDownRect* obj6 =
		new JXDownRect(this,
					JXWidget::kHElastic, JXWidget::kVElastic, ScaleLayout(10),ScaleLayout(169), ScaleLayoutSpan(10, 340),ScaleLayoutSpan(169, 52));
	assert( obj6 != NULL );

	JXStaticText* obj7 =
		new JXStaticText("Junk Mailbox:", this,
					JXWidget::kHElastic, JXWidget::kVElastic, ScaleLayout(20),ScaleLayout(159), ScaleLayoutSpan(20, 100),ScaleLayoutSpan(159, 20));
	assert( obj7 != NULL );

	mJunkPopup =
		new CMailboxPopup(false, obj6,
					JXWidget::kHElastic, JXWidget::kVElastic, ScaleLayout(15),ScaleLayout(15), ScaleLayoutSpan(15, 310),ScaleLayoutSpan(15, 25));
	assert( mJunkPopup != NULL );

	// Start listening
	ListenTo(mTieIdentity);
	ListenTo(mIdentityPopup);
}

void CPrefsAccountExtras::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXCheckbox::kPushed))
	{
		if (sender == mTieIdentity)
		{
			if (mTieIdentity->IsChecked())
				mIdentityPopup->Activate();
			else
				mIdentityPopup->Deactivate();
			return;
		}
	}
	else if(message.Is(JXMenu::kItemSelected))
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
				mIdentityPopup->DoNewIdentity(CPreferencesDialog::sPrefsDlog->GetCopyPrefs());
				break;
			
			// New identity wanted
			case eIdentityPopup_Edit:
				mIdentityPopup->DoEditIdentity(CPreferencesDialog::sPrefsDlog->GetCopyPrefs());
				break;
			
			// Delete existing identity
			case eIdentityPopup_Delete:
				mIdentityPopup->DoDeleteIdentity(CPreferencesDialog::sPrefsDlog->GetCopyPrefs());
				break;
			
			// Select an identity
			default:
				// We do nothing here
				break;
			}
		} 
	}

	CTabPanel::Receive(sender, message);
}

// Set prefs
void CPrefsAccountExtras::SetData(void* data)
{
	CMailAccount* maccount = dynamic_cast<CMailAccount*>(static_cast<CINETAccount*>(data));
	CCalendarAccount* caccount = dynamic_cast<CCalendarAccount*>(static_cast<CINETAccount*>(data));

	bool tie = false;
	cdstring id;
	if (maccount != NULL)
	{
		tie = maccount->GetTieIdentity();
		id = maccount->GetTiedIdentity();
	}
	else if (caccount != NULL)
	{
		tie = caccount->GetTieIdentity();
		id = caccount->GetTiedIdentity();
	}
	
	// Get new prefs
	CPreferences* new_prefs = CPreferencesDialog::sPrefsDlog->GetCopyPrefs();
	mIdentityPopup->Reset(new_prefs->mIdentities.GetValue());

	// Set first identity
	mTieIdentity->SetState(JBoolean(tie));

	// Set it in popup
	mIdentityPopup->SetIdentity(new_prefs, id);

	// Disable if not in use
	mIdentityPopup->SetActive(tie ? kTrue : kFalse);

	// Set drafts mailbox
	cdstring drafts;
	if (maccount != NULL)
		drafts = maccount->GetDraftsMailbox();
	mDraftsPopup->SetSelectedMbox(drafts, drafts.empty(), false);
	mDraftsPopup->SetActive((maccount != NULL) ? kTrue : kFalse);

	// Set junk mailbox
	cdstring junk;
	if (maccount != NULL)
		junk = maccount->GetJunkMailbox();
	mJunkPopup->SetSelectedMbox(junk, junk.empty(), false);
	mJunkPopup->SetActive((maccount != NULL) ? kTrue : kFalse);
}

// Force update of prefs
bool CPrefsAccountExtras::UpdateData(void* data)
{
	CMailAccount* maccount = dynamic_cast<CMailAccount*>(static_cast<CINETAccount*>(data));
	CCalendarAccount* caccount = dynamic_cast<CCalendarAccount*>(static_cast<CINETAccount*>(data));

	// Get new prefs
	CPreferences* new_prefs = CPreferencesDialog::sPrefsDlog->GetCopyPrefs();

	if (maccount != NULL)
	{
		maccount->SetTieIdentity(mTieIdentity->IsChecked());
		maccount->SetTiedIdentity(mIdentityPopup->GetIdentity(new_prefs).GetIdentity());

		cdstring drafts;
		if (mDraftsPopup->GetSelectedMboxName(drafts, true))
			maccount->SetDraftsMailbox(drafts);

		cdstring junk;
		if (mJunkPopup->GetSelectedMboxName(junk, true))
			maccount->SetJunkMailbox(junk);
	}
	else if (caccount != NULL)
	{
		caccount->SetTieIdentity(mTieIdentity->IsChecked());
		caccount->SetTiedIdentity(mIdentityPopup->GetIdentity(new_prefs).GetIdentity());
	}
	return true;
}
