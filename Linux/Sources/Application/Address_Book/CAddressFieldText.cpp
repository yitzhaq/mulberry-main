/*
    Copyright (c) 2007-2011 Cyrus Daboo. All rights reserved.
    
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


// Source for CAddressFieldText class

#include "CAddressFieldText.h"

#include "CStaticText.h"
#include "CTextField.h"
#include "CToolbarButton.h"

#include "TPopupMenu.h"

#include <cassert>

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// Default constructor
CAddressFieldText::CAddressFieldText(JXContainer* enclosure,
		const HSizingOption hSizing, const VSizingOption vSizing,
		const JCoordinate x, const JCoordinate y,
		const JCoordinate w, const JCoordinate h) :
		CAddressFieldBase(enclosure, hSizing, vSizing, x, y, w, h)
{
	mData = NULL;
}

// Default destructor
CAddressFieldText::~CAddressFieldText()
{
}

// O T H E R  M E T H O D S ____________________________________________________________________________

// Get details of sub-panes
void CAddressFieldText::OnCreate(void)
{
// begin JXLayout1

    CToolbarButton* obj1 =
        new CToolbarButton("", this,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(3),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(3,20),JXWidget::ScaleLayoutSpan(0,20));
    assert( obj1 != NULL );

    CToolbarButton* obj2 =
        new CToolbarButton("", this,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(3),JXWidget::ScaleLayout(1), JXWidget::ScaleLayoutSpan(3,20),JXWidget::ScaleLayoutSpan(1,20));
    assert( obj2 != NULL );

    CStaticText* obj3 =
        new CStaticText("", this,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(25),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(25,80),JXWidget::ScaleLayoutSpan(0,20));
    assert( obj3 != NULL );

    HPopupMenu* obj4 =
        new HPopupMenu("", this,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(106),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(106,102),JXWidget::ScaleLayoutSpan(0,20));
    assert( obj4 != NULL );

    mData =
        new CTextInputField(this,
                    JXWidget::kHElastic, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(210),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(210,280),JXWidget::ScaleLayoutSpan(0,20));
    assert( mData != NULL );

// end JXLayout1

    mAdd = obj1;
    mRemove = obj2;
    mTitle = obj3;
    mType = obj4;
	mDataMove = mData;

	// Do inherited
	CAddressFieldBase::OnCreate();
}

void CAddressFieldText::SetDetails(const cdstring& title, int type, const cdstring& data)
{
    // Cache this to check for changes later
    mOriginalType = type;
    mOriginalData = data;

    mTitle->SetText(title);
    if (type != 0)
        mType->SetValue(type);
    mData->SetText(data);
}

bool CAddressFieldText::GetDetails(int& newtype, cdstring& newdata)
{
    bool changed = false;
    
    if (mUsesType)
    {
        newtype = mType->GetValue();
        if (newtype != ((mOriginalType != 0) ? mOriginalType : 1))
            changed = true;
    }
    
    mData->GetText(newdata);
    if (newdata != mOriginalData)
        changed = true;
    
    return changed;
}
