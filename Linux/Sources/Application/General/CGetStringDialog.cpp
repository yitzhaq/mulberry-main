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

#include "CGetStringDialog.h"

#include "cdstring.h"
#include "CStaticText.h"
#include "CTextField.h"
#include "CXStringResources.h"

#include <JXTextButton.h>
#include <JXWindow.h>
#include <JXUpRect.h>

#include <jXGlobals.h>

#include <cassert>

CGetStringDialog::CGetStringDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor, kTrue)
{
	mPromptText = NULL;
	mStringInput = NULL;
	mOkBtn = NULL;
	mCancelBtn = NULL;
}

void CGetStringDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(390),JXWindow::ScaleLayout(125), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,390),JXWidget::ScaleLayoutSpan(0,125));
    assert( obj1 != NULL );

    mPromptText =
        new CStaticText("Text", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(20), JXWidget::ScaleLayoutSpan(15,350),JXWidget::ScaleLayoutSpan(20,20));
    assert( mPromptText != NULL );

    mStringInput =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(45), JXWidget::ScaleLayoutSpan(15,350),JXWidget::ScaleLayoutSpan(45,25));
    assert( mStringInput != NULL );

    mOkBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(300),JXWidget::ScaleLayout(90), JXWidget::ScaleLayoutSpan(300,70),JXWidget::ScaleLayoutSpan(90,25));
    assert( mOkBtn != NULL );
    mOkBtn->SetShortcuts("^M");

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(210),JXWidget::ScaleLayout(90), JXWidget::ScaleLayoutSpan(210,70),JXWidget::ScaleLayoutSpan(90,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

// end JXLayout
	SetButtons(mOkBtn, mCancelBtn);
}

bool CGetStringDialog::PoseDialog(int title, int prompt, cdstring& name)
{
	cdstring window;
	window.FromResource(title);
	cdstring titletxt;
	titletxt.FromResource(prompt);
	return _PoseDialog(window, titletxt, name);
}

bool CGetStringDialog::PoseDialog(const char* window, const char* title, cdstring& name)
{
	return _PoseDialog(rsrc::GetString(window), rsrc::GetString(title), name);
}

bool CGetStringDialog::PoseDialog(const char* title, cdstring& name)
{
	return _PoseDialog(NULL, rsrc::GetString(title), name);
}

bool CGetStringDialog::_PoseDialog(const char* window, const char* title, cdstring& name)
{
	bool result = false;

	CGetStringDialog* dlog = new CGetStringDialog(JXGetApplication());
	dlog->OnCreate();

	if (window != NULL)
		dlog->GetWindow()->SetTitle(window);

	dlog->mPromptText->SetText(title);
	dlog->mStringInput->SetText(name.c_str());
	
	// Test for OK
	if (dlog->DoModal(false) == kDialogClosed_OK)
	{
		name = dlog->mStringInput->GetText();
		result = true;
		dlog->Close();
	}

	return result;
}
