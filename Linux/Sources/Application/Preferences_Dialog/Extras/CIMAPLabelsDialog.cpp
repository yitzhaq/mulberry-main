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


// Source for CIMAPLabelsDialog class

#include "CIMAPLabelsDialog.h"

#include "CCharSpecials.h"
#include "CErrorHandler.h"
#include "CStaticText.h"
#include "CTextField.h"

#include "cdstring.h"

#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXUpRect.h>
#include <JXWindow.h>

#include <jXGlobals.h>

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// Default constructor
CIMAPLabelsDialog::CIMAPLabelsDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor, kTrue)
{
	mCancelBtn = NULL;
	mOkBtn = NULL;
	for(size_t i = 0; i < NMessage::eMaxLabels; i++)
	{
		mName[i] = NULL;
		mLabel[i] = NULL;
	}
}

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CIMAPLabelsDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(350),JXWindow::ScaleLayout(325), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,350),JXWidget::ScaleLayoutSpan(0,325));
    assert( obj1 != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Displayed Name:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(10,105),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj2 != NULL );

    JXStaticText* obj3 =
        new JXStaticText("IMAP Label Name:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(125,125),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj3 != NULL );

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kFixedRight, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(170),JXWidget::ScaleLayout(290), JXWidget::ScaleLayoutSpan(170,70),JXWidget::ScaleLayoutSpan(290,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

    mOkBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kFixedRight, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(260),JXWidget::ScaleLayout(290), JXWidget::ScaleLayoutSpan(260,70),JXWidget::ScaleLayoutSpan(290,25));
    assert( mOkBtn != NULL );
    mOkBtn->SetShortcuts("^M");

// end JXLayout
// begin JXLayout2

    mName[0] =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(42), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(42,20));
    assert( mName[0] != NULL );

    mLabel[0] =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(40), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(40,20));
    assert( mLabel[0] != NULL );

    mName[1] =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(72), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(72,20));
    assert( mName[1] != NULL );

    mLabel[1] =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(70), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(70,20));
    assert( mLabel[1] != NULL );

    mName[2] =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(102), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(102,20));
    assert( mName[2] != NULL );

    mLabel[2] =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(100), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(100,20));
    assert( mLabel[2] != NULL );

    mName[3] =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(132), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(132,20));
    assert( mName[3] != NULL );

    mLabel[3] =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(130), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(130,20));
    assert( mLabel[3] != NULL );

    mName[4] =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(162), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(162,20));
    assert( mName[4] != NULL );

    mLabel[4] =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(160,20));
    assert( mLabel[4] != NULL );

    mName[5] =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(192), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(192,20));
    assert( mName[5] != NULL );

    mLabel[5] =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(190), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(190,20));
    assert( mLabel[5] != NULL );

    mName[6] =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(222), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(222,20));
    assert( mName[6] != NULL );

    mLabel[6] =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(220), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(220,20));
    assert( mLabel[6] != NULL );

    mName[7] =
        new CStaticText("", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(252), JXWidget::ScaleLayoutSpan(20,95),JXWidget::ScaleLayoutSpan(252,20));
    assert( mName[7] != NULL );

    mLabel[7] =
        new CTextInputField(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(250), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(250,20));
    assert( mLabel[7] != NULL );

// end JXLayout2

	window->SetTitle("Change IMAP Label Names");
	SetButtons(mOkBtn, mCancelBtn);
}

void CIMAPLabelsDialog::SetDetails(const cdstrvect& names, const cdstrvect& labels)
{
	for(size_t i = 0; i < NMessage::eMaxLabels; i++)
	{
		mName[i]->SetText(names[i]);
		mLabel[i]->SetText(labels[i]);
	}
}

// Called during idle
bool CIMAPLabelsDialog::GetDetails(cdstrvect& labels)
{
	for(size_t i = 0; i < NMessage::eMaxLabels; i++)
	{
		labels[i] = mLabel[i]->GetText();
	}
	
	return true;
}

bool CIMAPLabelsDialog::ValidLabel(const cdstring& tlabel)
{
	// Cannot be empty
	if (tlabel.empty())
		return false;

	// Cannot start with backslash
	if (tlabel[0UL] == '\\')
		return false;
	
	// Must be an atom
	const char* p = tlabel.c_str();
	while(*p)
	{
		if (cINETChar[(unsigned char)*p] != 0)
			return false;
		p++;
	}
	
	return true;
}

JBoolean CIMAPLabelsDialog::OKToDeactivate()
{
	if (Cancelled())
	{
		return kTrue;
	}
	else
		return JBoolean(OnOK());
}

bool CIMAPLabelsDialog::OnOK()
{
	// Make sure all labels are valid
	for(size_t i = 0; i < NMessage::eMaxLabels; i++)
	{
		cdstring label = mLabel[i]->GetText();
		if (!ValidLabel(label))
		{
			CErrorHandler::PutStopAlertRsrc("Alerts::Preferences::InvalidIMAPLabel");
			return false;
		}
	}
	
	// Do OK action
	return true;
}

bool CIMAPLabelsDialog::PoseDialog(const cdstrvect& names, cdstrvect& labels)
{
	bool result = false;

	CIMAPLabelsDialog* dlog = new CIMAPLabelsDialog(JXGetApplication());
	dlog->OnCreate();
	dlog->SetDetails(names, labels);

	if (dlog->DoModal(false) == kDialogClosed_OK)
	{
		dlog->GetDetails(labels);
		result = true;
		dlog->Close();
	}

	return result;
}
