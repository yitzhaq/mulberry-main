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


// CPrefsAttachmentsRecv.cpp : implementation file
//

#include "CPrefsAttachmentsRecv.h"

#include "CIconLoader.h"
#include "CMulberryCommon.h"
#include "CPreferences.h"
#include "CPrefsEditMappings.h"
#include "CTextField.h"

#include "JXSecondaryRadioGroup.h"
#include "TPopupMenu.h"

#include <JXChooseSaveFile.h>
#include <JXDownRect.h>
#include <JXImageButton.h>
#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXTextCheckbox.h>
#include <JXTextRadioButton.h>
#include <jXGlobals.h>

#include <cassert>

/////////////////////////////////////////////////////////////////////////////
// CPrefsAttachmentsRecv property page

// Get details of sub-panes
void CPrefsAttachmentsRecv::OnCreate()
{
// begin JXLayout1

    mViewGroup =
        new JXSecondaryRadioGroup(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(10,360),JXWidget::ScaleLayoutSpan(10,50));
    assert( mViewGroup != NULL );

    JXStaticText* obj1 =
        new JXStaticText("Double-click Attachment to:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(15,165),JXWidget::ScaleLayoutSpan(0,20));
    assert( obj1 != NULL );

    JXTextRadioButton* obj2 =
        new JXTextRadioButton(1, "View it", mViewGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,15),JXWidget::ScaleLayoutSpan(10,5), JXWidget::ScaleLayoutSpan(25,70),JXWidget::ScaleLayoutSpan(15,20));
    assert( obj2 != NULL );

    JXTextRadioButton* obj3 =
        new JXTextRadioButton(2, "Save it to Disk", mViewGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,15),JXWidget::ScaleLayoutSpan(10,25), JXWidget::ScaleLayoutSpan(25,145),JXWidget::ScaleLayoutSpan(35,20));
    assert( obj3 != NULL );

    mSaveToGroup =
        new JXSecondaryRadioGroup(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(80), JXWidget::ScaleLayoutSpan(10,360),JXWidget::ScaleLayoutSpan(80,115));
    assert( mSaveToGroup != NULL );

    JXStaticText* obj4 =
        new JXStaticText("Save to Disk:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(70), JXWidget::ScaleLayoutSpan(15,85),JXWidget::ScaleLayoutSpan(70,20));
    assert( obj4 != NULL );

    JXTextRadioButton* obj5 =
        new JXTextRadioButton(1, "Ask for Location", mSaveToGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,15),JXWidget::ScaleLayoutSpan(80,5), JXWidget::ScaleLayoutSpan(25,120),JXWidget::ScaleLayoutSpan(85,20));
    assert( obj5 != NULL );

    JXDownRect* obj6 =
        new JXDownRect(mSaveToGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(80,35), JXWidget::ScaleLayoutSpan(20,340),JXWidget::ScaleLayoutSpan(115,75));
    assert( obj6 != NULL );

    JXTextRadioButton* obj7 =
        new JXTextRadioButton(2, "Use Default Location:", mSaveToGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,15),JXWidget::ScaleLayoutSpan(80,25), JXWidget::ScaleLayoutSpan(25,145),JXWidget::ScaleLayoutSpan(105,20));
    assert( obj7 != NULL );

    mDefaultDownload =
        new CTextInputField(obj6,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(20,10),JXWidget::ScaleLayoutSpan(115,15), JXWidget::ScaleLayoutSpan(30,310),JXWidget::ScaleLayoutSpan(130,20));
    assert( mDefaultDownload != NULL );

    mChooseDefault =
        new JXTextButton("Choose...", obj6,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(20,10),JXWidget::ScaleLayoutSpan(115,40), JXWidget::ScaleLayoutSpan(30,80),JXWidget::ScaleLayoutSpan(155,25));
    assert( mChooseDefault != NULL );

    mOpenGroup =
        new JXSecondaryRadioGroup(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(10,360),JXWidget::ScaleLayoutSpan(215,120));
    assert( mOpenGroup != NULL );

    JXStaticText* obj8 =
        new JXStaticText("Open after Save:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(205), JXWidget::ScaleLayoutSpan(15,105),JXWidget::ScaleLayoutSpan(205,20));
    assert( obj8 != NULL );

    JXTextRadioButton* obj9 =
        new JXTextRadioButton(1, "Always", mOpenGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(215,5), JXWidget::ScaleLayoutSpan(20,80),JXWidget::ScaleLayoutSpan(220,20));
    assert( obj9 != NULL );

    JXTextRadioButton* obj10 =
        new JXTextRadioButton(2, "Ask", mOpenGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(215,25), JXWidget::ScaleLayoutSpan(20,80),JXWidget::ScaleLayoutSpan(240,20));
    assert( obj10 != NULL );

    JXTextRadioButton* obj11 =
        new JXTextRadioButton(3, "Never", mOpenGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(215,45), JXWidget::ScaleLayoutSpan(20,80),JXWidget::ScaleLayoutSpan(260,20));
    assert( obj11 != NULL );

    mLaunchText =
        new JXTextCheckbox("Include Text Attachments", mOpenGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(215,70), JXWidget::ScaleLayoutSpan(20,170),JXWidget::ScaleLayoutSpan(285,20));
    assert( mLaunchText != NULL );

    mMappingsBtn =
        new JXImageButton(mOpenGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,255),JXWidget::ScaleLayoutSpan(215,10), JXWidget::ScaleLayoutSpan(265,32),JXWidget::ScaleLayoutSpan(225,32));
    assert( mMappingsBtn != NULL );

    JXStaticText* obj12 =
        new JXStaticText("Launch:", mOpenGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,15),JXWidget::ScaleLayoutSpan(215,95), JXWidget::ScaleLayoutSpan(25,55),JXWidget::ScaleLayoutSpan(310,20));
    assert( obj12 != NULL );

    mShellLaunch =
        new CTextInputField(mOpenGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,70),JXWidget::ScaleLayoutSpan(215,95), JXWidget::ScaleLayoutSpan(80,260),JXWidget::ScaleLayoutSpan(310,20));
    assert( mShellLaunch != NULL );

    JXStaticText* obj13 =
        new JXStaticText("Mappings", mOpenGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,241),JXWidget::ScaleLayoutSpan(215,43), JXWidget::ScaleLayoutSpan(251,65),JXWidget::ScaleLayoutSpan(258,20));
    assert( obj13 != NULL );

// end JXLayout1

	mMappingsBtn->SetImage(CIconLoader::GetIcon(IDI_EXPLICITMAPPING, mMappingsBtn, 32, 0x00CCCCCC), kFalse);

	// Start listening
	ListenTo(mSaveToGroup);
	ListenTo(mChooseDefault);
	ListenTo(mMappingsBtn);
}

void CPrefsAttachmentsRecv::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXRadioGroup::kSelectionChanged))
	{
		const JXRadioGroup::SelectionChanged* radio_sel = dynamic_cast<const JXRadioGroup::SelectionChanged*>(&message);
		if (!radio_sel) return;
		if (sender == mSaveToGroup)
		{
			OnSaveToGroup();
			return;
		}
	}
	else if (message.Is(JXButton::kPushed))
	{
		if (sender == mChooseDefault)
		{
			OnChooseDefaultDownload();
			return;
		}
		else if (sender == mMappingsBtn)
		{
			OnExplicitMapping();
			return;
		}
	}
}

// Set up params for DDX
void CPrefsAttachmentsRecv::SetData(void* data)
{
	CPreferences* prefs = (CPreferences*) data;

	// Set values
	mViewGroup->SelectItem(prefs->mViewDoubleClick.GetValue() ? 1 : 2);
	mSaveToGroup->SelectItem(prefs->mAskDownload.GetValue() ? 1 : 2);
	OnSaveToGroup();
	mDefaultDownload->SetText(prefs->mDefaultDownload.GetValue());
	mOpenGroup->SelectItem(prefs->mAppLaunch.GetValue() + 1);
	mLaunchText->SetState(JBoolean(prefs->mLaunchText.GetValue()));
#ifdef NOTYET
	mShellLaunch->SetText(prefs->mShellLaunch.GetValue());
#endif
	
	mMappings = prefs->mMIMEMappings.GetValue();
	mMapChange = false;
}

// Get params from DDX
bool CPrefsAttachmentsRecv::UpdateData(void* data)
{
	CPreferences* prefs = (CPreferences*) data;

	// Get values
	prefs->mViewDoubleClick.SetValue(mViewGroup->GetSelectedItem() == 1);
	prefs->mAskDownload.SetValue(mSaveToGroup->GetSelectedItem() == 1);
	prefs->mDefaultDownload.SetValue(cdstring(mDefaultDownload->GetText()));
	prefs->mAppLaunch.SetValue((EAppLaunch) (mOpenGroup->GetSelectedItem() - 1));
	prefs->mLaunchText.SetValue(mLaunchText->IsChecked());
	if (mMapChange)
		prefs->mMIMEMappings.SetValue(mMappings);
#ifdef NOTYET
	prefs->mShellLaunch.SetValue(cdstring(mShellLaunch->GetText()));
#endif
	
	return true;
}

/////////////////////////////////////////////////////////////////////////////
// CPrefsAttachmentsRecv message handlers

void CPrefsAttachmentsRecv::OnSaveToGroup()
{
	if (mSaveToGroup->GetSelectedItem() == 1)
	{
		mDefaultDownload->Deactivate();
		mChooseDefault->Deactivate();
	}
	else
	{
		mDefaultDownload->Activate();
		mChooseDefault->Activate();
	}
}

void CPrefsAttachmentsRecv::OnChooseDefaultDownload()
{
	JString pname;
	if (JXGetChooseSaveFile()->ChooseRWPath("Choose a Download directory:", NULL, mDefaultDownload->GetText(), &pname))
		mDefaultDownload->SetText(pname.GetCString());
}

void CPrefsAttachmentsRecv::OnExplicitMapping()
{
	// Local copy for modification
	CMIMEMapVector change = mMappings;

	// Let DialogHandler process events
	if (CPrefsEditMappings::PoseDialog(&change))
	{
		mMapChange = true;
		mMappings = change;
	}
}
