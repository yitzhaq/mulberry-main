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


// CMessagePartProp.cpp : implementation file
//


#include "CMessagePartProp.h"

#include "CAttachment.h"
#include "CMIMESupport.h"
#include "CStaticText.h"
#include "CTextDisplay.h"

#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXUpRect.h>
#include <JXWindow.h>

#include <jXGlobals.h>

#include <cassert>

/////////////////////////////////////////////////////////////////////////////
// CMessagePartProp dialog

CMessagePartProp::CMessagePartProp(JXDirector* supervisor)
	: CDialogDirector(supervisor)
{
	mOKBtn = NULL;
	mCancelBtn = NULL;
	mName = NULL;
	mType = NULL;
	mEncoding = NULL;
	mID = NULL;
	mDisposition = NULL;
	mDescription = NULL;
	mParams = NULL;
	mOpenWith = NULL;
}

/////////////////////////////////////////////////////////////////////////////
// CMessagePartProp message handlers

void CMessagePartProp::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(405),JXWindow::ScaleLayout(295), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,405),JXWidget::ScaleLayoutSpan(0,295));
    assert( obj1 != NULL );

    mOKBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(315),JXWidget::ScaleLayout(260), JXWidget::ScaleLayoutSpan(315,70),JXWidget::ScaleLayoutSpan(260,25));
    assert( mOKBtn != NULL );
    mOKBtn->SetShortcuts("^M");

    mCancelBtn =
        new JXTextButton("Cancel All", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(215),JXWidget::ScaleLayout(260), JXWidget::ScaleLayoutSpan(215,80),JXWidget::ScaleLayoutSpan(260,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

    JXStaticText* obj2 =
        new JXStaticText("Name:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(12), JXWidget::ScaleLayoutSpan(10,50),JXWidget::ScaleLayoutSpan(12,20));
    assert( obj2 != NULL );

    mName =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(85),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(85,305),JXWidget::ScaleLayoutSpan(10,20));
    assert( mName != NULL );

    JXStaticText* obj3 =
        new JXStaticText("Type:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(37), JXWidget::ScaleLayoutSpan(10,50),JXWidget::ScaleLayoutSpan(37,20));
    assert( obj3 != NULL );

    mType =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(85),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(85,305),JXWidget::ScaleLayoutSpan(35,20));
    assert( mType != NULL );

    JXStaticText* obj4 =
        new JXStaticText("Encoding:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(62), JXWidget::ScaleLayoutSpan(10,66),JXWidget::ScaleLayoutSpan(62,20));
    assert( obj4 != NULL );

    mEncoding =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(85),JXWidget::ScaleLayout(60), JXWidget::ScaleLayoutSpan(85,305),JXWidget::ScaleLayoutSpan(60,20));
    assert( mEncoding != NULL );

    JXStaticText* obj5 =
        new JXStaticText("ID:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(87), JXWidget::ScaleLayoutSpan(10,70),JXWidget::ScaleLayoutSpan(87,20));
    assert( obj5 != NULL );

    mID =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(85),JXWidget::ScaleLayout(85), JXWidget::ScaleLayoutSpan(85,305),JXWidget::ScaleLayoutSpan(85,20));
    assert( mID != NULL );

    JXStaticText* obj6 =
        new JXStaticText("Disposition:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(112), JXWidget::ScaleLayoutSpan(10,72),JXWidget::ScaleLayoutSpan(112,20));
    assert( obj6 != NULL );

    mDisposition =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(85),JXWidget::ScaleLayout(110), JXWidget::ScaleLayoutSpan(85,305),JXWidget::ScaleLayoutSpan(110,20));
    assert( mDisposition != NULL );

    JXStaticText* obj7 =
        new JXStaticText("Description:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(137), JXWidget::ScaleLayoutSpan(10,73),JXWidget::ScaleLayoutSpan(137,20));
    assert( obj7 != NULL );

    mDescription =
        new CTextDisplay(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(85),JXWidget::ScaleLayout(135), JXWidget::ScaleLayoutSpan(85,305),JXWidget::ScaleLayoutSpan(135,40));
    assert( mDescription != NULL );

    JXStaticText* obj8 =
        new JXStaticText("Parameters:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(180), JXWidget::ScaleLayoutSpan(10,73),JXWidget::ScaleLayoutSpan(180,20));
    assert( obj8 != NULL );

    mParams =
        new CTextDisplay(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(85),JXWidget::ScaleLayout(180), JXWidget::ScaleLayoutSpan(85,305),JXWidget::ScaleLayoutSpan(180,40));
    assert( mParams != NULL );

    JXStaticText* obj9 =
        new JXStaticText("Open with:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(227), JXWidget::ScaleLayoutSpan(10,72),JXWidget::ScaleLayoutSpan(227,20));
    assert( obj9 != NULL );

    mOpenWith =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(85),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(85,305),JXWidget::ScaleLayoutSpan(225,20));
    assert( mOpenWith != NULL );

// end JXLayout

	window->SetTitle("Message Part Properties");
	SetButtons(mOKBtn, mCancelBtn);

	mName->SetBorderWidth(kJXDefaultBorderWidth);
	mType->SetBorderWidth(kJXDefaultBorderWidth);
	mEncoding->SetBorderWidth(kJXDefaultBorderWidth);
	mID->SetBorderWidth(kJXDefaultBorderWidth);
	mDisposition->SetBorderWidth(kJXDefaultBorderWidth);
	mDescription->SetBorderWidth(kJXDefaultBorderWidth);
	mParams->SetBorderWidth(kJXDefaultBorderWidth);
	mOpenWith->SetBorderWidth(kJXDefaultBorderWidth);
}

void CMessagePartProp::SetFields(const CAttachment& attach, bool multi)
{
	const CMIMEContent& content = attach.GetContent();

	mName->SetText(attach.GetMappedName(true, true));
	mType->SetText(content.GetContentTypeText() + "/" + content.GetContentSubtypeText());
	mEncoding->SetText(content.GetTransferEncodingText());
	mID->SetText(content.GetContentId());
	mDisposition->SetText(content.GetContentDispositionText());
	mDescription->SetText(content.GetContentDescription());
	cdstring params;
	for(int i = 0; i < content.CountContentParameters(); i++)
	{
		params += content.GetContentParameterText(i);
		params += "\n";
	}
	mParams->SetText(params);
	mOpenWith->SetText(CMIMESupport::MapMIMEToApp(attach));

	if (!multi)
	{
		mCancelBtn->Hide();

		// Move OK to center
		mOKBtn->CenterWithinEnclosure(kTrue, kFalse);
	}
}

bool CMessagePartProp::PoseDialog(const CAttachment& attach, bool multi)
{
	// Create the dialog and give it the message
	CMessagePartProp* dlog = new CMessagePartProp(JXGetApplication());
	dlog->OnCreate();
	dlog->SetFields(attach, multi);
	
	// Let DialogHandler process events
	if (dlog->DoModal(false) == kDialogClosed_OK)
	{
		dlog->Close();
		return true;
	}

	return false;
}
