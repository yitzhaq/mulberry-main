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


// Source for CSearchOptionsDialog class

#include "CSearchOptionsDialog.h"

#include "CPreferences.h"

#include <JXEngravedRect.h>
#include <JXIntegerInput.h>
#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXTextCheckbox.h>
#include <JXUpRect.h>
#include <JXWindow.h>
#include "CInputField.h"

#include <jXGlobals.h>

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// Default constructor
CSearchOptionsDialog::CSearchOptionsDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor)
{
	mMultiple = NULL;
	mMaximum = NULL;
	mLoadBalance = NULL;
	mOpenFirst = NULL;
	mOKBtn = NULL;
	mCancelBtn = NULL;
}

// Default destructor
CSearchOptionsDialog::~CSearchOptionsDialog()
{
}

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CSearchOptionsDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(270),JXWindow::ScaleLayout(160), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,270),JXWidget::ScaleLayoutSpan(0,160));
    assert( obj1 != NULL );

    JXEngravedRect* obj2 =
        new JXEngravedRect(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(15), JXWidget::ScaleLayoutSpan(10,250),JXWidget::ScaleLayoutSpan(15,65));
    assert( obj2 != NULL );

    mMultiple =
        new JXTextCheckbox("Simultaneous Searching", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(15,200),JXWidget::ScaleLayoutSpan(5,20));
    assert( mMultiple != NULL );

    JXStaticText* obj3 =
        new JXStaticText("Maximum Number:", obj2,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,15),JXWidget::ScaleLayoutSpan(15,12), JXWidget::ScaleLayoutSpan(25,115),JXWidget::ScaleLayoutSpan(27,20));
    assert( obj3 != NULL );

    mMaximum =
        new CInputField<JXIntegerInput>(obj2,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(130),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(130,50),JXWidget::ScaleLayoutSpan(10,20));
    assert( mMaximum != NULL );

    mLoadBalance =
        new JXTextCheckbox("Load Balance Multiple Accounts", obj2,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,15),JXWidget::ScaleLayoutSpan(15,35), JXWidget::ScaleLayoutSpan(25,215),JXWidget::ScaleLayoutSpan(50,20));
    assert( mLoadBalance != NULL );

    mOpenFirst =
        new JXTextCheckbox("Open First Matching Mailbox", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(90), JXWidget::ScaleLayoutSpan(15,195),JXWidget::ScaleLayoutSpan(90,20));
    assert( mOpenFirst != NULL );

    mOKBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(180),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(180,70),JXWidget::ScaleLayoutSpan(125,25));
    assert( mOKBtn != NULL );
    mOKBtn->SetShortcuts("^M");

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(90),JXWidget::ScaleLayout(125), JXWidget::ScaleLayoutSpan(90,70),JXWidget::ScaleLayoutSpan(125,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

// end JXLayout
	window->SetTitle("Search Options");
	SetButtons(mOKBtn, mCancelBtn);

	ListenTo(mMultiple);

	SetItems();
}

// Handle buttons
void CSearchOptionsDialog::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXCheckbox::kPushed))
	{
		if (sender == mMultiple)
		{
			if (mMultiple->IsChecked())
			{
				mMaximum->Activate();
				mLoadBalance->Activate();
			}
			else
			{
				mMaximum->Deactivate();
				mLoadBalance->Deactivate();
			}
		}
	}

	CDialogDirector::Receive(sender, message);
}

// Set items from prefs
void CSearchOptionsDialog::SetItems()
{
	mMultiple->SetState(JBoolean(CPreferences::sPrefs->mMultipleSearch.GetValue()));
	mMaximum->SetValue(CPreferences::sPrefs->mNumberMultipleSearch.GetValue());
	mLoadBalance->SetState(JBoolean(CPreferences::sPrefs->mLoadBalanceSearch.GetValue()));
	mOpenFirst->SetState(JBoolean(CPreferences::sPrefs->mOpenFirstSearchResult.GetValue()));
}

// Set prefs from items
void CSearchOptionsDialog::GetItems()
{
	CPreferences::sPrefs->mMultipleSearch.SetValue(mMultiple->IsChecked());
	JInteger temp;
	mMaximum->GetValue(&temp);
	CPreferences::sPrefs->mNumberMultipleSearch.SetValue(temp);
	CPreferences::sPrefs->mLoadBalanceSearch.SetValue(mLoadBalance->IsChecked());
	CPreferences::sPrefs->mOpenFirstSearchResult.SetValue(mOpenFirst->IsChecked());
}

// Do dialog
bool CSearchOptionsDialog::PoseDialog()
{
	bool result = false;

	CSearchOptionsDialog* dlog = new CSearchOptionsDialog(JXGetApplication());

	// Test for OK
	if (dlog->DoModal() == kDialogClosed_OK)
	{
		dlog->GetItems();
		result = true;
		dlog->Close();
	}

	return result;
}
