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


// CCacheMessageDialog.cpp : implementation file
//

#include "CCacheMessageDialog.h"

#include <JXWindow.h>
#include <JXUpRect.h>
#include <JXTextButton.h>
#include <JXIntegerInput.h>
#include <JXStaticText.h>
#include "CInputField.h"

#include <jXGlobals.h>

#include <cassert>

/////////////////////////////////////////////////////////////////////////////
// CCacheMessageDialog dialog


CCacheMessageDialog::CCacheMessageDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor)
{
	mEnterCtrl = NULL;
	mOKBtn = NULL;
	mCancelBtn = NULL;
}

void CCacheMessageDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(280),JXWindow::ScaleLayout(110), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,280),JXWidget::ScaleLayoutSpan(0,110));
    assert( obj1 != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Goto Message Number:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(25),JXWidget::ScaleLayout(25), JXWidget::ScaleLayoutSpan(25,150),JXWidget::ScaleLayoutSpan(25,20));
    assert( obj2 != NULL );

    mEnterCtrl =
        new CInputField<JXIntegerInput>(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(170),JXWidget::ScaleLayout(25), JXWidget::ScaleLayoutSpan(170,75),JXWidget::ScaleLayoutSpan(25,20));
    assert( mEnterCtrl != NULL );

    mOKBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(75), JXWidget::ScaleLayoutSpan(190,70),JXWidget::ScaleLayoutSpan(75,25));
    assert( mOKBtn != NULL );
    mOKBtn->SetShortcuts("^M");

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(100),JXWidget::ScaleLayout(75), JXWidget::ScaleLayoutSpan(100,70),JXWidget::ScaleLayoutSpan(75,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

// end JXLayout

	window->SetTitle("Messages");
	SetButtons(mOKBtn, mCancelBtn);
	mEnterCtrl->SetValue(1);
}

bool CCacheMessageDialog::PoseDialog(unsigned long& goto_num)
{
	bool result = false;

	CCacheMessageDialog* dlog = new CCacheMessageDialog(JXGetApplication());

	// Test for OK
	if (dlog->DoModal() == kDialogClosed_OK)
	{
		// Get the number
		JInteger temp;
		dlog->mEnterCtrl->GetValue(&temp);
		goto_num = temp;

		result = true;
		dlog->Close();
	}

	return result;
}
