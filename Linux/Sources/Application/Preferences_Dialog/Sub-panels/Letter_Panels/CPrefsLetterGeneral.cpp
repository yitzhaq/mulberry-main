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


// Source for CPrefsLetterGeneral class

#include "CPrefsLetterGeneral.h"

#include "CMailboxPopup.h"
#include "CMulberryApp.h"
#include "CPreferences.h"
#include "CPrefsEditCaption.h"
#include "CPrefsEditHeadFoot.h"
#include "CTextField.h"

#include <JXDownRect.h>
#include <JXIntegerInput.h>
#include <JXInputField.h>
#include "JXSecondaryRadioGroup.h"
#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXTextCheckbox.h>
#include <JXTextRadioButton.h>
#include "CInputField.h"

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CPrefsLetterGeneral::OnCreate()
{
// begin JXLayout1

    JXStaticText* obj1 =
        new JXStaticText("Default Domain for\nOutgoing Email:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(10,115),JXWidget::ScaleLayoutSpan(0,35));
    assert( obj1 != NULL );

    mMailDomain =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(5,20));
    assert( mMailDomain != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Tab Width:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(10,70),JXWidget::ScaleLayoutSpan(35,20));
    assert( obj2 != NULL );

    mSpacesPerTab =
        new CInputField<JXIntegerInput>(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(33), JXWidget::ScaleLayoutSpan(125,40),JXWidget::ScaleLayoutSpan(33,20));
    assert( mSpacesPerTab != NULL );

    mTabSpace =
        new JXTextCheckbox("Use Spaces for Tabs", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(175),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(175,155),JXWidget::ScaleLayoutSpan(35,20));
    assert( mTabSpace != NULL );

    JXStaticText* obj3 =
        new JXStaticText("Wrap Length:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(58), JXWidget::ScaleLayoutSpan(10,85),JXWidget::ScaleLayoutSpan(58,20));
    assert( obj3 != NULL );

    mWrapLength =
        new CInputField<JXIntegerInput>(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(56), JXWidget::ScaleLayoutSpan(125,40),JXWidget::ScaleLayoutSpan(56,20));
    assert( mWrapLength != NULL );

    JXStaticText* obj4 =
        new JXStaticText("Reply Prefix:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(81), JXWidget::ScaleLayoutSpan(10,95),JXWidget::ScaleLayoutSpan(81,20));
    assert( obj4 != NULL );

    mReplyQuote =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(79), JXWidget::ScaleLayoutSpan(125,60),JXWidget::ScaleLayoutSpan(79,20));
    assert( mReplyQuote != NULL );

    JXStaticText* obj5 =
        new JXStaticText("Caption:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(195),JXWidget::ScaleLayout(81), JXWidget::ScaleLayoutSpan(195,55),JXWidget::ScaleLayoutSpan(81,20));
    assert( obj5 != NULL );

    mReplySetBtn =
        new JXTextButton("Set...", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(250),JXWidget::ScaleLayout(78), JXWidget::ScaleLayoutSpan(250,50),JXWidget::ScaleLayoutSpan(78,20));
    assert( mReplySetBtn != NULL );

    JXStaticText* obj6 =
        new JXStaticText("Forward Prefix:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(106), JXWidget::ScaleLayoutSpan(10,95),JXWidget::ScaleLayoutSpan(106,20));
    assert( obj6 != NULL );

    mForwardQuote =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(104), JXWidget::ScaleLayoutSpan(125,60),JXWidget::ScaleLayoutSpan(104,20));
    assert( mForwardQuote != NULL );

    JXStaticText* obj7 =
        new JXStaticText("Caption:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(195),JXWidget::ScaleLayout(106), JXWidget::ScaleLayoutSpan(195,55),JXWidget::ScaleLayoutSpan(106,20));
    assert( obj7 != NULL );

    mForwardSetBtn =
        new JXTextButton("Set...", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(250),JXWidget::ScaleLayout(103), JXWidget::ScaleLayoutSpan(250,50),JXWidget::ScaleLayoutSpan(103,20));
    assert( mForwardSetBtn != NULL );

    JXStaticText* obj8 =
        new JXStaticText("Forward Subject:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(129), JXWidget::ScaleLayoutSpan(10,105),JXWidget::ScaleLayoutSpan(129,20));
    assert( obj8 != NULL );

    mForwardSubject =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(125),JXWidget::ScaleLayout(127), JXWidget::ScaleLayoutSpan(125,210),JXWidget::ScaleLayoutSpan(127,20));
    assert( mForwardSubject != NULL );

    JXStaticText* obj9 =
        new JXStaticText("Print Captions:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(160),JXWidget::ScaleLayout(152), JXWidget::ScaleLayoutSpan(160,90),JXWidget::ScaleLayoutSpan(152,20));
    assert( obj9 != NULL );

    mPrintSetBtn =
        new JXTextButton("Set...", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(250),JXWidget::ScaleLayout(149), JXWidget::ScaleLayoutSpan(250,50),JXWidget::ScaleLayoutSpan(149,20));
    assert( mPrintSetBtn != NULL );

    mSeparateBCC =
        new JXTextCheckbox("Separate Bcc Message with Caption:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(175), JXWidget::ScaleLayoutSpan(15,235),JXWidget::ScaleLayoutSpan(175,20));
    assert( mSeparateBCC != NULL );

    mBCCCaption =
        new JXTextButton("Set...", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(250),JXWidget::ScaleLayout(172), JXWidget::ScaleLayoutSpan(250,50),JXWidget::ScaleLayoutSpan(172,20));
    assert( mBCCCaption != NULL );

    mSaveGroup =
        new JXSecondaryRadioGroup(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(215), JXWidget::ScaleLayoutSpan(10,360),JXWidget::ScaleLayoutSpan(215,95));
    assert( mSaveGroup != NULL );

    mSaveToFile =
        new JXTextRadioButton(0, "Always Save to Disk", mSaveGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,5),JXWidget::ScaleLayoutSpan(215,7), JXWidget::ScaleLayoutSpan(15,150),JXWidget::ScaleLayoutSpan(222,20));
    assert( mSaveToFile != NULL );

    mSaveToMailbox =
        new JXTextRadioButton(1, "Always Save to Mailbox", mSaveGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,5),JXWidget::ScaleLayoutSpan(215,27), JXWidget::ScaleLayoutSpan(15,170),JXWidget::ScaleLayoutSpan(242,20));
    assert( mSaveToMailbox != NULL );

    mSaveToMailboxName =
        new CTextInputField(mSaveGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,32),JXWidget::ScaleLayoutSpan(215,52), JXWidget::ScaleLayoutSpan(42,260),JXWidget::ScaleLayoutSpan(267,20));
    assert( mSaveToMailboxName != NULL );

    mSaveToMailboxPopup =
        new CMailboxPopupButton(false,mSaveGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,302),JXWidget::ScaleLayoutSpan(215,54), JXWidget::ScaleLayoutSpan(312,30),JXWidget::ScaleLayoutSpan(269,16));
    assert( mSaveToMailboxPopup != NULL );

    mSaveChoose =
        new JXTextRadioButton(2, "Allow Choice of where to Save", mSaveGroup,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(10,5),JXWidget::ScaleLayoutSpan(215,72), JXWidget::ScaleLayoutSpan(15,210),JXWidget::ScaleLayoutSpan(287,20));
    assert( mSaveChoose != NULL );

    JXStaticText* obj10 =
        new JXStaticText("Save Draft", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(205), JXWidget::ScaleLayoutSpan(15,70),JXWidget::ScaleLayoutSpan(205,20));
    assert( obj10 != NULL );

    mAutoSaveDrafts =
        new JXTextCheckbox("Save Draft for Recovery Every:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(15),JXWidget::ScaleLayout(320), JXWidget::ScaleLayoutSpan(15,205),JXWidget::ScaleLayoutSpan(320,20));
    assert( mAutoSaveDrafts != NULL );

    mAutoSaveDraftsInterval =
        new CInputField<JXIntegerInput>(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(220),JXWidget::ScaleLayout(318), JXWidget::ScaleLayoutSpan(220,40),JXWidget::ScaleLayoutSpan(318,20));
    assert( mAutoSaveDraftsInterval != NULL );

    JXStaticText* obj11 =
        new JXStaticText("seconds", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(265),JXWidget::ScaleLayout(320), JXWidget::ScaleLayoutSpan(265,60),JXWidget::ScaleLayoutSpan(320,20));
    assert( obj11 != NULL );

// end JXLayout1

	if (!CMulberryApp::sApp->LoadedPrefs())
		mSaveToMailboxPopup->Deactivate();

	// Start listening
	ListenTo(mReplySetBtn);
	ListenTo(mForwardSetBtn);
	ListenTo(mPrintSetBtn);
	ListenTo(mSeparateBCC);
	ListenTo(mBCCCaption);
	ListenTo(mSaveGroup);
	ListenTo(mSaveToMailboxPopup);
	ListenTo(mAutoSaveDrafts);
}

void CPrefsLetterGeneral::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXButton::kPushed))
	{
		if (sender == mReplySetBtn)
		{
			EditCaption(&mCopyPrefs->mReplyStart,
						NULL,
						&mCopyPrefs->mReplyEnd,
						NULL,
						&mCopyPrefs->mReplyCursorTop,
						NULL,
						NULL,
						NULL);
			return;
		}
		else if (sender == mForwardSetBtn)
		{
			EditCaption(&mCopyPrefs->mForwardStart,
						NULL,
						&mCopyPrefs->mForwardEnd,
						NULL,
						&mCopyPrefs->mForwardCursorTop,
						NULL,
						NULL,
						NULL);
			return;
		}
		else if (sender == mPrintSetBtn)
		{
			EditCaption(&mCopyPrefs->mHeaderCaption,
						&mCopyPrefs->mLtrHeaderCaption,
						&mCopyPrefs->mFooterCaption,
						&mCopyPrefs->mLtrFooterCaption,
						NULL,
						&mCopyPrefs->mHeaderBox,
						&mCopyPrefs->mFooterBox,
						&mCopyPrefs->mPrintSummary);
			return;
		}
		else if (sender == mBCCCaption)
		{
			EditBCCCaption();
			return;
		}
	}
	else if (message.Is(JXCheckbox::kPushed))
	{
		if (sender == mSeparateBCC)
		{
			mBCCCaption->SetActive(mSeparateBCC->IsChecked());
		}
		else if (sender == mAutoSaveDrafts)
		{
			mAutoSaveDraftsInterval->SetActive(mAutoSaveDrafts->IsChecked());
		}
	}
	else if (message.Is(JXRadioGroup::kSelectionChanged))
	{
		const JXRadioGroup::SelectionChanged* radio_sel = dynamic_cast<const JXRadioGroup::SelectionChanged*>(&message);
		if (!radio_sel) return;
		if (sender == mSaveGroup)
		{
			if (mSaveGroup->GetSelectedItem() != eSaveDraftToMailbox)
			{
				mSaveToMailboxName->Deactivate();
				mSaveToMailboxPopup->Deactivate();
			}
			else
			{
				mSaveToMailboxName->Activate();
				mSaveToMailboxPopup->Activate();
			}
			return;
		}
	}
	else if(message.Is(JXMenu::kItemSelected))
	{
    	if (sender == mSaveToMailboxPopup)
    	{
			const JXMenu::ItemSelected* is = 
				dynamic_cast<const JXMenu::ItemSelected*>(&message);			
			OnChangeSaveTo(is->GetIndex());
			return;
		} 
		
	}
	
	CTabPanel::Receive(sender, message);
}

// Set prefs
void CPrefsLetterGeneral::SetData(void* data)
{
	CPreferences* copyPrefs = (CPreferences*) data;

	// Save ref to prefs
	mCopyPrefs = copyPrefs;

	mMailDomain->SetText(copyPrefs->mMailDomain.GetValue());

	// Copy text to edit fields
	mSpacesPerTab->SetLimits(1, 32767);
	mSpacesPerTab->SetIsRequired();
	mSpacesPerTab->SetValue(copyPrefs->spaces_per_tab.GetValue());
	mTabSpace->SetState(JBoolean(copyPrefs->mTabSpace.GetValue()));
	mWrapLength->SetLimits(0, 32767);
	mWrapLength->SetIsRequired();
	mWrapLength->SetValue(copyPrefs->wrap_length.GetValue());

	mReplyQuote->SetText(copyPrefs->mReplyQuote.GetValue());
	mForwardQuote->SetText(copyPrefs->mForwardQuote.GetValue());
	mForwardSubject->SetText(copyPrefs->mForwardSubject.GetValue());

	mSeparateBCC->SetState(JBoolean(copyPrefs->mSeparateBCC.GetValue()));
	if (!mSeparateBCC->IsChecked())
		mBCCCaption->Deactivate();

	mSaveGroup->SelectItem(copyPrefs->mSaveOptions.GetValue().GetValue());

	mSaveToMailboxName->SetText(copyPrefs->mSaveMailbox.GetValue());

	if (copyPrefs->mSaveOptions.GetValue().GetValue() != eSaveDraftToMailbox)
	{
		mSaveToMailboxName->Deactivate();
		mSaveToMailboxPopup->Deactivate();
	}
	
	mAutoSaveDrafts->SetState(copyPrefs->mAutoSaveDrafts.GetValue());
	mAutoSaveDraftsInterval->SetLimits(0, 32767);
	mAutoSaveDraftsInterval->SetIsRequired();
	mAutoSaveDraftsInterval->SetValue(copyPrefs->mAutoSaveDraftsInterval.GetValue());
	mAutoSaveDraftsInterval->SetActive(copyPrefs->mAutoSaveDrafts.GetValue());
}

// Force update of prefs
bool CPrefsLetterGeneral::UpdateData(void* data)
{
	CPreferences* copyPrefs = (CPreferences*) data;

	copyPrefs->mMailDomain.SetValue(cdstring(mMailDomain->GetText()));

	// Copy info from panel into prefs
	JInteger value;
	if (mSpacesPerTab->GetValue(&value))
		copyPrefs->spaces_per_tab.SetValue(value);
	copyPrefs->mTabSpace.SetValue(mTabSpace->IsChecked());
	if (mWrapLength->GetValue(&value))
		copyPrefs->wrap_length.SetValue(value);

	copyPrefs->mReplyQuote.SetValue(cdstring(mReplyQuote->GetText()));
	copyPrefs->mForwardQuote.SetValue(cdstring(mForwardQuote->GetText()));
	copyPrefs->mForwardSubject.SetValue(cdstring(mForwardSubject->GetText()));

	copyPrefs->mSeparateBCC.SetValue(mSeparateBCC->IsChecked());
	
	copyPrefs->mSaveOptions.SetValue((ESaveOptions) mSaveGroup->GetSelectedItem());

	copyPrefs->mSaveMailbox.SetValue(cdstring(mSaveToMailboxName->GetText()));

	copyPrefs->mAutoSaveDrafts.SetValue(mAutoSaveDrafts->IsChecked());
	if (mAutoSaveDraftsInterval->GetValue(&value))
		copyPrefs->mAutoSaveDraftsInterval.SetValue(value);
	
	return true;
}

// Edit caption
void CPrefsLetterGeneral::EditCaption(CPreferenceValueMap<cdstring>* text1,
								CPreferenceValueMap<cdstring>* text2,
								CPreferenceValueMap<cdstring>* text3,
								CPreferenceValueMap<cdstring>* text4,
								CPreferenceValueMap<bool>* cursor_top,
								CPreferenceValueMap<bool>* box1,
								CPreferenceValueMap<bool>* box2,
								CPreferenceValueMap<bool>* summary)
{
	CPrefsEditCaption::PoseDialog(mCopyPrefs, text1, text2, text3, text4, cursor_top, box1, box2, summary);
}

// Edit bcc caption
void CPrefsLetterGeneral::EditBCCCaption()
{
	cdstring title = "Set BCC Caption";
	if (CPrefsEditHeadFoot::PoseDialog(mCopyPrefs->mBCCCaption.Value(), title, mCopyPrefs, false))
		mCopyPrefs->mBCCCaption.SetDirty();
}

// Change move to
void CPrefsLetterGeneral::OnChangeSaveTo(JIndex nID)
{
	cdstring mbox_name;
	if (mSaveToMailboxPopup->GetSelectedMboxName(mbox_name))
		mSaveToMailboxName->SetText(mbox_name);
}
