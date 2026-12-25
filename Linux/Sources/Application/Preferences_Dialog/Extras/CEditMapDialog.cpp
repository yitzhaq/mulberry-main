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


// CEditMapDialog.cpp : implementation file
//


#include "CEditMapDialog.h"

#include "CMIMEMap.h"
#include "CTextField.h"

#include <JXRadioGroup.h>
#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXTextRadioButton.h>
#include <JXUpRect.h>
#include <JXWindow.h>

#include <jXGlobals.h>

#include <cassert>

/////////////////////////////////////////////////////////////////////////////
// CEditMapDialog dialog


CEditMapDialog::CEditMapDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor, kTrue)
{
	mOkBtn = NULL;
	mCancelBtn = NULL;
	mType = NULL;
	mSubtype = NULL;
	mSuffix = NULL;
	mAppLaunch = NULL;
}

void CEditMapDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(290),JXWindow::ScaleLayout(195), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,290),JXWidget::ScaleLayoutSpan(0,195));
    assert( obj1 != NULL );

    mOkBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kFixedRight, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(200),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(200,70),JXWidget::ScaleLayoutSpan(160,25));
    assert( mOkBtn != NULL );
    mOkBtn->SetShortcuts("^M");

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kFixedRight, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(110),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(110,70),JXWidget::ScaleLayoutSpan(160,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

    JXStaticText* obj2 =
        new JXStaticText("MIME Type:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(12), JXWidget::ScaleLayoutSpan(10,90),JXWidget::ScaleLayoutSpan(12,20));
    assert( obj2 != NULL );

    mType =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(105),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(105,160),JXWidget::ScaleLayoutSpan(10,20));
    assert( mType != NULL );

    JXStaticText* obj3 =
        new JXStaticText("MIME Subtype:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(37), JXWidget::ScaleLayoutSpan(10,95),JXWidget::ScaleLayoutSpan(37,20));
    assert( obj3 != NULL );

    mSubtype =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(105),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(105,160),JXWidget::ScaleLayoutSpan(35,20));
    assert( mSubtype != NULL );

    JXStaticText* obj4 =
        new JXStaticText("File Extension:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(62), JXWidget::ScaleLayoutSpan(10,95),JXWidget::ScaleLayoutSpan(62,20));
    assert( obj4 != NULL );

    mSuffix =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(105),JXWidget::ScaleLayout(60), JXWidget::ScaleLayoutSpan(105,60),JXWidget::ScaleLayoutSpan(60,20));
    assert( mSuffix != NULL );

    mAppLaunch =
        new JXRadioGroup(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(100), JXWidget::ScaleLayoutSpan(15,250),JXWidget::ScaleLayoutSpan(100,40));
    assert( mAppLaunch != NULL );

    JXStaticText* obj5 =
        new JXStaticText("Open File after Download:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(90), JXWidget::ScaleLayoutSpan(20,155),JXWidget::ScaleLayoutSpan(90,20));
    assert( obj5 != NULL );

    JXTextRadioButton* obj6 =
        new JXTextRadioButton(1, "Always", mAppLaunch,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(15,10),JXWidget::ScaleLayoutSpan(100,10), JXWidget::ScaleLayoutSpan(25,70),JXWidget::ScaleLayoutSpan(110,20));
    assert( obj6 != NULL );

    JXTextRadioButton* obj7 =
        new JXTextRadioButton(2, "Ask", mAppLaunch,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(15,90),JXWidget::ScaleLayoutSpan(100,10), JXWidget::ScaleLayoutSpan(105,70),JXWidget::ScaleLayoutSpan(110,20));
    assert( obj7 != NULL );

    JXTextRadioButton* obj8 =
        new JXTextRadioButton(3, "Never", mAppLaunch,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(15,170),JXWidget::ScaleLayoutSpan(100,10), JXWidget::ScaleLayoutSpan(185,70),JXWidget::ScaleLayoutSpan(110,20));
    assert( obj8 != NULL );

// end JXLayout
	window->SetTitle("MIME Mapping");
	SetButtons(mOkBtn, mCancelBtn);
}

/////////////////////////////////////////////////////////////////////////////
// CEditMapDialog message handlers

void CEditMapDialog::SetMap(const CMIMEMap& aMap)
{
	mType->SetText(aMap.GetMIMEType());
	mSubtype->SetText(aMap.GetMIMESubtype());
	mSuffix->SetText(aMap.GetFileSuffix());
	mAppLaunch->SelectItem(aMap.GetAppLaunch() + 1);
}

void CEditMapDialog::GetMap(CMIMEMap& aMap)
{
	aMap.SetMIMEType(cdstring(mType->GetText()));
	aMap.SetMIMESubtype(cdstring(mSubtype->GetText()));
	aMap.SetFileSuffix(cdstring(mSuffix->GetText()));
	aMap.SetAppLaunch((EAppLaunch) (mAppLaunch->GetSelectedItem() - 1));
}

bool CEditMapDialog::PoseDialog(CMIMEMap& aMap)
{
	bool result = false;

	CEditMapDialog* dlog = new CEditMapDialog(JXGetApplication());
	dlog->OnCreate();
	dlog->SetMap(aMap);

	if (dlog->DoModal(false) == kDialogClosed_OK)
	{
		dlog->GetMap(aMap);
		result = true;
		dlog->Close();
	}

	return result;
}
