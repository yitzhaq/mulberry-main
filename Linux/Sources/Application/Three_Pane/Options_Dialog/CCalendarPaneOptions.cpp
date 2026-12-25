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


// Source for CCalendarPaneOptions class

#include "CCalendarPaneOptions.h"

#include "CCalendarViewOptions.h"
#include "CDivider.h"
#include "CUserActionOptions.h"

#include <JXColormap.h>
#include <JXStaticText.h>
#include <JXUpRect.h>

#include <cassert>

// Static members

// Do various bits
void CCalendarPaneOptions::OnCreate()
{
// begin JXLayout1

    mListPreview1 =
        new CUserActionOptions(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(40), JXWidget::ScaleLayoutSpan(0,200),JXWidget::ScaleLayoutSpan(40,120));
    assert( mListPreview1 != NULL );

    JXUpRect* obj1 =
        new JXUpRect(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,200),JXWidget::ScaleLayoutSpan(0,25));
    assert( obj1 != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Calendar Store Pane", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(5,158),JXWidget::ScaleLayoutSpan(5,15));
    assert( obj2 != NULL );
    obj2->SetFontSize(10);
    const JFontStyle obj2_style(kTrue, kFalse, 0, kFalse, (GetColormap())->GetBlackColor());
    obj2->SetFontStyle(obj2_style);

    JXStaticText* obj3 =
        new JXStaticText("To Preview Calendars", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(25), JXWidget::ScaleLayoutSpan(5,155),JXWidget::ScaleLayoutSpan(25,15));
    assert( obj3 != NULL );
    obj3->SetFontSize(10);
    const JFontStyle obj3_style(kTrue, kFalse, 0, kFalse, (GetColormap())->GetBlackColor());
    obj3->SetFontStyle(obj3_style);

    CDivider* obj4 =
        new CDivider(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(160),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(160,35),JXWidget::ScaleLayoutSpan(30,2));
    assert( obj4 != NULL );

    mListFullView1 =
        new CUserActionOptions(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(180), JXWidget::ScaleLayoutSpan(0,200),JXWidget::ScaleLayoutSpan(180,120));
    assert( mListFullView1 != NULL );

    JXStaticText* obj5 =
        new JXStaticText("To Open a Calendar", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(165), JXWidget::ScaleLayoutSpan(5,145),JXWidget::ScaleLayoutSpan(165,15));
    assert( obj5 != NULL );
    obj5->SetFontSize(10);
    const JFontStyle obj5_style(kTrue, kFalse, 0, kFalse, (GetColormap())->GetBlackColor());
    obj5->SetFontStyle(obj5_style);

    CDivider* obj6 =
        new CDivider(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(150),JXWidget::ScaleLayout(170), JXWidget::ScaleLayoutSpan(150,45),JXWidget::ScaleLayoutSpan(170,2));
    assert( obj6 != NULL );

    mItemsPreview1 =
        new CUserActionOptions(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(200),JXWidget::ScaleLayout(40), JXWidget::ScaleLayoutSpan(200,200),JXWidget::ScaleLayoutSpan(40,120));
    assert( mItemsPreview1 != NULL );

    JXUpRect* obj7 =
        new JXUpRect(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(200),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(200,200),JXWidget::ScaleLayoutSpan(0,25));
    assert( obj7 != NULL );

    JXStaticText* obj8 =
        new JXStaticText("Calendar Pane", obj7,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(200,5),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(205,148),JXWidget::ScaleLayoutSpan(5,15));
    assert( obj8 != NULL );
    obj8->SetFontSize(10);
    const JFontStyle obj8_style(kTrue, kFalse, 0, kFalse, (GetColormap())->GetBlackColor());
    obj8->SetFontStyle(obj8_style);

    JXStaticText* obj9 =
        new JXStaticText("To Preview an Item", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(205),JXWidget::ScaleLayout(25), JXWidget::ScaleLayoutSpan(205,125),JXWidget::ScaleLayoutSpan(25,15));
    assert( obj9 != NULL );
    obj9->SetFontSize(10);
    const JFontStyle obj9_style(kTrue, kFalse, 0, kFalse, (GetColormap())->GetBlackColor());
    obj9->SetFontStyle(obj9_style);

    CDivider* obj10 =
        new CDivider(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(330),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(330,65),JXWidget::ScaleLayoutSpan(30,2));
    assert( obj10 != NULL );

    mItemsFullView1 =
        new CUserActionOptions(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(200),JXWidget::ScaleLayout(180), JXWidget::ScaleLayoutSpan(200,200),JXWidget::ScaleLayoutSpan(180,120));
    assert( mItemsFullView1 != NULL );

    JXStaticText* obj11 =
        new JXStaticText("To Open an Item", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(205),JXWidget::ScaleLayout(165), JXWidget::ScaleLayoutSpan(205,125),JXWidget::ScaleLayoutSpan(165,15));
    assert( obj11 != NULL );
    obj11->SetFontSize(10);
    const JFontStyle obj11_style(kTrue, kFalse, 0, kFalse, (GetColormap())->GetBlackColor());
    obj11->SetFontStyle(obj11_style);

    CDivider* obj12 =
        new CDivider(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(330),JXWidget::ScaleLayout(170), JXWidget::ScaleLayoutSpan(330,65),JXWidget::ScaleLayoutSpan(170,2));
    assert( obj12 != NULL );

    JXUpRect* obj13 =
        new JXUpRect(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(400),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(400,200),JXWidget::ScaleLayoutSpan(0,25));
    assert( obj13 != NULL );

    JXStaticText* obj14 =
        new JXStaticText("Event Preview", obj13,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(400,5),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(405,148),JXWidget::ScaleLayoutSpan(5,15));
    assert( obj14 != NULL );
    obj14->SetFontSize(10);
    const JFontStyle obj14_style(kTrue, kFalse, 0, kFalse, (GetColormap())->GetBlackColor());
    obj14->SetFontStyle(obj14_style);

    JXStaticText* obj15 =
        new JXStaticText("Preview Options", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(405),JXWidget::ScaleLayout(25), JXWidget::ScaleLayoutSpan(405,110),JXWidget::ScaleLayoutSpan(25,15));
    assert( obj15 != NULL );
    obj15->SetFontSize(10);
    const JFontStyle obj15_style(kTrue, kFalse, 0, kFalse, (GetColormap())->GetBlackColor());
    obj15->SetFontStyle(obj15_style);

    CDivider* obj16 =
        new CDivider(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(515),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(515,80),JXWidget::ScaleLayoutSpan(30,2));
    assert( obj16 != NULL );

    CDivider* obj17 =
        new CDivider(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(200),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(200,2),JXWidget::ScaleLayoutSpan(30,335));
    assert( obj17 != NULL );

    CDivider* obj18 =
        new CDivider(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(400),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(400,2),JXWidget::ScaleLayoutSpan(30,335));
    assert( obj18 != NULL );

// end JXLayout1

    mListPreview1->OnCreate();
    mListFullView1->OnCreate();
    mItemsPreview1->OnCreate();
    mItemsFullView1->OnCreate();

    mListPreview = mListPreview1;
    mListFullView = mListFullView1;
    mItemsPreview = mItemsPreview1;
    mItemsFullView = mItemsFullView1;
}

void CCalendarPaneOptions::SetData(const CUserAction& listPreview,
									const CUserAction& listFullView,
									const CUserAction& itemsPreview,
									const CUserAction& itemsFullView,
									const CCalendarViewOptions& options,
									bool is3pane)
{
	SetCommonViewData(listPreview, listFullView, itemsPreview, itemsFullView, is3pane);
}

void CCalendarPaneOptions::GetData(CUserAction& listPreview,
									CUserAction& listFullView,
									CUserAction& itemsPreview,
									CUserAction& itemsFullView,
									CCalendarViewOptions& options)
{
	GetCommonViewData(listPreview, listFullView, itemsPreview, itemsFullView);
}
