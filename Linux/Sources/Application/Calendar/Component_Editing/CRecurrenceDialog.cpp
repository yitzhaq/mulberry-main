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

#include "CRecurrenceDialog.h"

#include "CDateTimeZoneSelect.h"
#include "CDivider.h"
#include "CNumberEdit.h"

#include "CICalendarRecurrence.h"

#include <JXWindow.h>
#include <JXUpRect.h>
#include <JXFlatRect.h>
#include <JXStaticText.h>
#include <JXTextButton.h>
#include "JXTextPushButton.h"
#include <JXTextRadioButton.h>
#include <JXRadioGroup.h>
#include <JXTextCheckbox.h>
#include "TPopupMenu.h"

#include <jXGlobals.h>

#include <string.h>

#include <cassert>

// ---------------------------------------------------------------------------
//	CRecurrenceDialog														  [public]
/**
	Default constructor */

CRecurrenceDialog::CRecurrenceDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor)
{
	mOccursInterval = NULL;
	mOccursFreq = NULL;
	mOccursGroup = NULL;
	mOccursForEver = NULL;
	mOccursCount = NULL;
	mOccursUntil = NULL;
	mOccursCounter = NULL;
	mOccursDateTimeZone = NULL;
	mByDayView = NULL;
	mByDayPopup = NULL;
	mBySetPosPopup = NULL;
	mCancelBtn = NULL;
	mOKBtn = NULL;
	::memset(mByMonth, 0, sizeof(mByMonth));
	::memset(mByMonthDay, 0, sizeof(mByMonthDay));
	::memset(mByMonthDayLast, 0, sizeof(mByMonthDayLast));
	::memset(mByDay, 0, sizeof(mByDay));
}


// ---------------------------------------------------------------------------
//	~CRecurrenceDialog														  [public]
/**
	Destructor */

CRecurrenceDialog::~CRecurrenceDialog()
{
}

#pragma mark -

void CRecurrenceDialog::OnCreate()
{
	// Get UI items
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(540),JXWindow::ScaleLayout(430), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,540),JXWidget::ScaleLayoutSpan(0,430));
    assert( obj1 != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Every:", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(10,47),JXWidget::ScaleLayoutSpan(10,20));
    assert( obj2 != NULL );

    mOccursInterval =
        new CNumberEdit(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(60),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(60,70),JXWidget::ScaleLayoutSpan(10,20));
    assert( mOccursInterval != NULL );

    mOccursFreq =
        new HPopupMenu("",obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(140),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(140,110),JXWidget::ScaleLayoutSpan(10,20));
    assert( mOccursFreq != NULL );

    mOccursGroup =
        new JXRadioGroup(obj1,
                    JXWidget::kFixedRight, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(35), JXWidget::ScaleLayoutSpan(10,100),JXWidget::ScaleLayoutSpan(35,80));
    assert( mOccursGroup != NULL );
    mOccursGroup->SetBorderWidth(0);

    mOccursForEver =
        new JXTextRadioButton(1, "For Ever", mOccursGroup,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayoutSpan(10,0),JXWidget::ScaleLayoutSpan(35,0), JXWidget::ScaleLayoutSpan(10,100),JXWidget::ScaleLayoutSpan(35,20));
    assert( mOccursForEver != NULL );

    mOccursCount =
        new JXTextRadioButton(2, "For:", mOccursGroup,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayoutSpan(10,0),JXWidget::ScaleLayoutSpan(35,30), JXWidget::ScaleLayoutSpan(10,90),JXWidget::ScaleLayoutSpan(65,20));
    assert( mOccursCount != NULL );

    mOccursUntil =
        new JXTextRadioButton(3, "Until:", mOccursGroup,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayoutSpan(10,0),JXWidget::ScaleLayoutSpan(35,60), JXWidget::ScaleLayoutSpan(10,90),JXWidget::ScaleLayoutSpan(95,20));
    assert( mOccursUntil != NULL );

    mOccursCounter =
        new CNumberEdit(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(115),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(115,70),JXWidget::ScaleLayoutSpan(65,20));
    assert( mOccursCounter != NULL );

    JXStaticText* obj3 =
        new JXStaticText("time(s)", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(190,47),JXWidget::ScaleLayoutSpan(65,20));
    assert( obj3 != NULL );

    mOccursDateTimeZone =
        new CDateTimeZoneSelect(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(110),JXWidget::ScaleLayout(90), JXWidget::ScaleLayoutSpan(110,400),JXWidget::ScaleLayoutSpan(90,30));
    assert( mOccursDateTimeZone != NULL );

    JXStaticText* obj4 =
        new JXStaticText("By Month", obj1,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(130), JXWidget::ScaleLayoutSpan(5,65),JXWidget::ScaleLayoutSpan(130,20));
    assert( obj4 != NULL );

    CDivider* obj5 =
        new CDivider(obj1,
                    JXWidget::kHElastic, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(70),JXWidget::ScaleLayout(140), JXWidget::ScaleLayoutSpan(70,460),JXWidget::ScaleLayoutSpan(140,2));
    assert( obj5 != NULL );

    mByMonth[0] =
        new JXTextPushButton("Jan", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(30),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(30,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[0] != NULL );

    mByMonth[1] =
        new JXTextPushButton("Feb", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(70),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(70,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[1] != NULL );

    mByMonth[2] =
        new JXTextPushButton("Mar", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(110),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(110,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[2] != NULL );

    mByMonth[3] =
        new JXTextPushButton("Apr", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(150),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(150,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[3] != NULL );

    mByMonth[4] =
        new JXTextPushButton("May", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(190,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[4] != NULL );

    mByMonth[5] =
        new JXTextPushButton("Jun", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(230),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(230,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[5] != NULL );

    mByMonth[6] =
        new JXTextPushButton("Jul", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(270),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(270,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[6] != NULL );

    mByMonth[7] =
        new JXTextPushButton("Aug", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(310),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(310,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[7] != NULL );

    mByMonth[8] =
        new JXTextPushButton("Sep", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(350),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(350,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[8] != NULL );

    mByMonth[9] =
        new JXTextPushButton("Oct", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(390),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(390,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[9] != NULL );

    mByMonth[10] =
        new JXTextPushButton("Nov", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(430),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(430,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[10] != NULL );

    mByMonth[11] =
        new JXTextPushButton("Dec", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(470),JXWidget::ScaleLayout(160), JXWidget::ScaleLayoutSpan(470,40),JXWidget::ScaleLayoutSpan(160,20));
    assert( mByMonth[11] != NULL );

    JXStaticText* obj6 =
        new JXStaticText("By Day of Month", obj1,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(195), JXWidget::ScaleLayoutSpan(5,105),JXWidget::ScaleLayoutSpan(195,20));
    assert( obj6 != NULL );

    CDivider* obj7 =
        new CDivider(obj1,
                    JXWidget::kHElastic, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(113),JXWidget::ScaleLayout(205), JXWidget::ScaleLayoutSpan(113,110),JXWidget::ScaleLayoutSpan(205,2));
    assert( obj7 != NULL );

    mByMonthDay[0] =
        new JXTextPushButton("1", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(10,30),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByMonthDay[0] != NULL );

    mByMonthDay[1] =
        new JXTextPushButton("2", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(40),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(40,30),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByMonthDay[1] != NULL );

    mByMonthDay[2] =
        new JXTextPushButton("3", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(70),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(70,30),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByMonthDay[2] != NULL );

    mByMonthDay[3] =
        new JXTextPushButton("4", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(100),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(100,30),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByMonthDay[3] != NULL );

    mByMonthDay[4] =
        new JXTextPushButton("5", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(130),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(130,30),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByMonthDay[4] != NULL );

    mByMonthDay[5] =
        new JXTextPushButton("6", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(160),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(160,30),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByMonthDay[5] != NULL );

    mByMonthDay[6] =
        new JXTextPushButton("7", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(190,30),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByMonthDay[6] != NULL );

    mByMonthDay[7] =
        new JXTextPushButton("8", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(10,30),JXWidget::ScaleLayoutSpan(245,20));
    assert( mByMonthDay[7] != NULL );

    mByMonthDay[8] =
        new JXTextPushButton("9", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(40),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(40,30),JXWidget::ScaleLayoutSpan(245,20));
    assert( mByMonthDay[8] != NULL );

    mByMonthDay[9] =
        new JXTextPushButton("10", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(70),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(70,30),JXWidget::ScaleLayoutSpan(245,20));
    assert( mByMonthDay[9] != NULL );

    mByMonthDay[10]  =
        new JXTextPushButton("11", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(100),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(100,30),JXWidget::ScaleLayoutSpan(245,20));
    assert( mByMonthDay[10]  != NULL );

    mByMonthDay[11]  =
        new JXTextPushButton("12", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(130),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(130,30),JXWidget::ScaleLayoutSpan(245,20));
    assert( mByMonthDay[11]  != NULL );

    mByMonthDay[12]  =
        new JXTextPushButton("13", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(160),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(160,30),JXWidget::ScaleLayoutSpan(245,20));
    assert( mByMonthDay[12]  != NULL );

    mByMonthDay[13]  =
        new JXTextPushButton("14", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(245), JXWidget::ScaleLayoutSpan(190,30),JXWidget::ScaleLayoutSpan(245,20));
    assert( mByMonthDay[13]  != NULL );

    mByMonthDay[14]  =
        new JXTextPushButton("15", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(265), JXWidget::ScaleLayoutSpan(10,30),JXWidget::ScaleLayoutSpan(265,20));
    assert( mByMonthDay[14]  != NULL );

    mByMonthDay[15]  =
        new JXTextPushButton("16", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(40),JXWidget::ScaleLayout(265), JXWidget::ScaleLayoutSpan(40,30),JXWidget::ScaleLayoutSpan(265,20));
    assert( mByMonthDay[15]  != NULL );

    mByMonthDay[16]  =
        new JXTextPushButton("17", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(70),JXWidget::ScaleLayout(265), JXWidget::ScaleLayoutSpan(70,30),JXWidget::ScaleLayoutSpan(265,20));
    assert( mByMonthDay[16]  != NULL );

    mByMonthDay[17]  =
        new JXTextPushButton("18", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(100),JXWidget::ScaleLayout(265), JXWidget::ScaleLayoutSpan(100,30),JXWidget::ScaleLayoutSpan(265,20));
    assert( mByMonthDay[17]  != NULL );

    mByMonthDay[18]  =
        new JXTextPushButton("19", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(130),JXWidget::ScaleLayout(265), JXWidget::ScaleLayoutSpan(130,30),JXWidget::ScaleLayoutSpan(265,20));
    assert( mByMonthDay[18]  != NULL );

    mByMonthDay[19]  =
        new JXTextPushButton("20", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(160),JXWidget::ScaleLayout(265), JXWidget::ScaleLayoutSpan(160,30),JXWidget::ScaleLayoutSpan(265,20));
    assert( mByMonthDay[19]  != NULL );

    mByMonthDay[20]  =
        new JXTextPushButton("21", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(265), JXWidget::ScaleLayoutSpan(190,30),JXWidget::ScaleLayoutSpan(265,20));
    assert( mByMonthDay[20]  != NULL );

    mByMonthDay[21]  =
        new JXTextPushButton("22", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(285), JXWidget::ScaleLayoutSpan(10,30),JXWidget::ScaleLayoutSpan(285,20));
    assert( mByMonthDay[21]  != NULL );

    mByMonthDay[22]  =
        new JXTextPushButton("23", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(40),JXWidget::ScaleLayout(285), JXWidget::ScaleLayoutSpan(40,30),JXWidget::ScaleLayoutSpan(285,20));
    assert( mByMonthDay[22]  != NULL );

    mByMonthDay[23]  =
        new JXTextPushButton("24", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(70),JXWidget::ScaleLayout(285), JXWidget::ScaleLayoutSpan(70,30),JXWidget::ScaleLayoutSpan(285,20));
    assert( mByMonthDay[23]  != NULL );

    mByMonthDay[24]  =
        new JXTextPushButton("25", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(100),JXWidget::ScaleLayout(285), JXWidget::ScaleLayoutSpan(100,30),JXWidget::ScaleLayoutSpan(285,20));
    assert( mByMonthDay[24]  != NULL );

    mByMonthDay[25]  =
        new JXTextPushButton("26", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(130),JXWidget::ScaleLayout(285), JXWidget::ScaleLayoutSpan(130,30),JXWidget::ScaleLayoutSpan(285,20));
    assert( mByMonthDay[25]  != NULL );

    mByMonthDay[26]  =
        new JXTextPushButton("27", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(160),JXWidget::ScaleLayout(285), JXWidget::ScaleLayoutSpan(160,30),JXWidget::ScaleLayoutSpan(285,20));
    assert( mByMonthDay[26]  != NULL );

    mByMonthDay[27]  =
        new JXTextPushButton("28", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(285), JXWidget::ScaleLayoutSpan(190,30),JXWidget::ScaleLayoutSpan(285,20));
    assert( mByMonthDay[27]  != NULL );

    mByMonthDay[28]  =
        new JXTextPushButton("29", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(305), JXWidget::ScaleLayoutSpan(10,30),JXWidget::ScaleLayoutSpan(305,20));
    assert( mByMonthDay[28]  != NULL );

    mByMonthDay[29]  =
        new JXTextPushButton("30", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(40),JXWidget::ScaleLayout(305), JXWidget::ScaleLayoutSpan(40,30),JXWidget::ScaleLayoutSpan(305,20));
    assert( mByMonthDay[29]  != NULL );

    mByMonthDay[30]  =
        new JXTextPushButton("31", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(70),JXWidget::ScaleLayout(305), JXWidget::ScaleLayoutSpan(70,30),JXWidget::ScaleLayoutSpan(305,20));
    assert( mByMonthDay[30]  != NULL );

    mByMonthDayLast[0]  =
        new JXTextPushButton("-1", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(340), JXWidget::ScaleLayoutSpan(10,30),JXWidget::ScaleLayoutSpan(340,20));
    assert( mByMonthDayLast[0]  != NULL );

    mByMonthDayLast[1]  =
        new JXTextPushButton("-2", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(40),JXWidget::ScaleLayout(340), JXWidget::ScaleLayoutSpan(40,30),JXWidget::ScaleLayoutSpan(340,20));
    assert( mByMonthDayLast[1]  != NULL );

    mByMonthDayLast[2]  =
        new JXTextPushButton("-3", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(70),JXWidget::ScaleLayout(340), JXWidget::ScaleLayoutSpan(70,30),JXWidget::ScaleLayoutSpan(340,20));
    assert( mByMonthDayLast[2]  != NULL );

    mByMonthDayLast[3]  =
        new JXTextPushButton("-4", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(100),JXWidget::ScaleLayout(340), JXWidget::ScaleLayoutSpan(100,30),JXWidget::ScaleLayoutSpan(340,20));
    assert( mByMonthDayLast[3]  != NULL );

    mByMonthDayLast[4]  =
        new JXTextPushButton("-5", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(130),JXWidget::ScaleLayout(340), JXWidget::ScaleLayoutSpan(130,30),JXWidget::ScaleLayoutSpan(340,20));
    assert( mByMonthDayLast[4]  != NULL );

    mByMonthDayLast[5]  =
        new JXTextPushButton("-6", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(160),JXWidget::ScaleLayout(340), JXWidget::ScaleLayoutSpan(160,30),JXWidget::ScaleLayoutSpan(340,20));
    assert( mByMonthDayLast[5]  != NULL );

    mByMonthDayLast[6]  =
        new JXTextPushButton("-7", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(340), JXWidget::ScaleLayoutSpan(190,30),JXWidget::ScaleLayoutSpan(340,20));
    assert( mByMonthDayLast[6]  != NULL );

    JXStaticText* obj8 =
        new JXStaticText("By Day", obj1,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(245),JXWidget::ScaleLayout(195), JXWidget::ScaleLayoutSpan(245,65),JXWidget::ScaleLayoutSpan(195,20));
    assert( obj8 != NULL );

    CDivider* obj9 =
        new CDivider(obj1,
                    JXWidget::kHElastic, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(300),JXWidget::ScaleLayout(205), JXWidget::ScaleLayoutSpan(300,230),JXWidget::ScaleLayoutSpan(205,2));
    assert( obj9 != NULL );

    mByDay[0] =
        new JXTextPushButton("Sun", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(250),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(250,40),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByDay[0] != NULL );

    mByDay[1] =
        new JXTextPushButton("Mon", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(290),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(290,40),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByDay[1] != NULL );

    mByDay[2] =
        new JXTextPushButton("Tue", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(330),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(330,40),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByDay[2] != NULL );

    mByDay[3] =
        new JXTextPushButton("Wed", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(370),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(370,40),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByDay[3] != NULL );

    mByDay[4] =
        new JXTextPushButton("Thu", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(410),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(410,40),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByDay[4] != NULL );

    mByDay[5] =
        new JXTextPushButton("Fri", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(450),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(450,40),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByDay[5] != NULL );

    mByDay[6] =
        new JXTextPushButton("Sat", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(490),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(490,40),JXWidget::ScaleLayoutSpan(225,20));
    assert( mByDay[6] != NULL );

    mByDayView =
        new JXFlatRect(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(250),JXWidget::ScaleLayout(265), JXWidget::ScaleLayoutSpan(250,280),JXWidget::ScaleLayoutSpan(265,20));
    assert( mByDayView != NULL );

    mByDayPopup =
        new HPopupMenu("",mByDayView,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayoutSpan(250,0),JXWidget::ScaleLayoutSpan(265,0), JXWidget::ScaleLayoutSpan(250,150),JXWidget::ScaleLayoutSpan(265,20));
    assert( mByDayPopup != NULL );

    JXStaticText* obj10 =
        new JXStaticText("it occurs in the Month", mByDayView,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayoutSpan(250,150),JXWidget::ScaleLayoutSpan(265,0), JXWidget::ScaleLayoutSpan(400,130),JXWidget::ScaleLayoutSpan(265,20));
    assert( obj10 != NULL );
    obj10->SetFontSize(10);

    JXStaticText* obj11 =
        new JXStaticText("By Position it Occurs in the Current Set", obj1,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(245),JXWidget::ScaleLayout(305), JXWidget::ScaleLayoutSpan(245,235),JXWidget::ScaleLayoutSpan(305,20));
    assert( obj11 != NULL );

    CDivider* obj12 =
        new CDivider(obj1,
                    JXWidget::kHElastic, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(480),JXWidget::ScaleLayout(315), JXWidget::ScaleLayoutSpan(480,50),JXWidget::ScaleLayoutSpan(315,2));
    assert( obj12 != NULL );

    mBySetPosPopup =
        new HPopupMenu("",obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(250),JXWidget::ScaleLayout(340), JXWidget::ScaleLayoutSpan(250,250),JXWidget::ScaleLayoutSpan(340,20));
    assert( mBySetPosPopup != NULL );

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kFixedLeft, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(310),JXWidget::ScaleLayout(390), JXWidget::ScaleLayoutSpan(310,85),JXWidget::ScaleLayoutSpan(390,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

    mOKBtn =
        new JXTextButton("OK", obj1,
                    JXWidget::kFixedRight, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(425),JXWidget::ScaleLayout(390), JXWidget::ScaleLayoutSpan(425,85),JXWidget::ScaleLayoutSpan(390,25));
    assert( mOKBtn != NULL );
    mOKBtn->SetShortcuts("^M");

// end JXLayout
	window->SetTitle("Recurrence");
	SetButtons(mOKBtn, mCancelBtn);


	mOccursInterval->OnCreate(1, 0x7FFFFFFF);
	mOccursFreq->SetMenuItems("Year(s) %r | Month(s) %r | Week(s) %r | Day(s) %r | Hour(s) %r | Minute(s) %r | Second(s) %r");
	mOccursFreq->SetValue(eOccurs_Daily);
	mOccursCounter->OnCreate(1, 0x7FFFFFFF);
	mOccursDateTimeZone->OnCreate();

	mByDayPopup->SetMenuItems("Any Time %r | The 1st Time %r | The 2nd Time %r | The 3rd Time %r | The 4th Time %r | The 2nd Last Time %r | The Last Time %r");
	mByDayPopup->SetValue(1);

	mBySetPosPopup->SetMenuItems("All Items %r | The 1st One Only %r | The Last One Only %r");
	mBySetPosPopup->SetValue(1);

	// Listen to some controls
	ListenTo(mOccursFreq);
	ListenTo(mOccursGroup);
	
	// Init controls
	DoOccursFreq(eOccurs_Daily);
	DoOccursGroup(eOccurs_ForEver);

	// Focus on summary
}

// Handle controls
void CRecurrenceDialog::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXRadioGroup::kSelectionChanged))
	{
		const JXRadioGroup::SelectionChanged* radio_sel = dynamic_cast<const JXRadioGroup::SelectionChanged*>(&message);
		if (!radio_sel) return;
		JIndex index = radio_sel->GetID();
		if (sender == mOccursGroup)
			DoOccursGroup(index);
		return;
	}
	else if(message.Is(JXMenu::kItemSelected))
	{
		const JXMenu::ItemSelected* is = dynamic_cast<const JXMenu::ItemSelected*>(&message);
		if (sender == mOccursFreq)
		{
			DoOccursFreq(is->GetIndex());
			return;
		}
	}
	
	CDialogDirector::Receive(sender, message);
}

void CRecurrenceDialog::DoOccursFreq(JIndex value)
{
	// Hide the relative day in month controls if not Yearly or Monthly
	switch(value)
	{
	case eOccurs_Yearly:
	case eOccurs_Monthly:
		mByDayView->SetVisible(true);
		break;
	default:
		mByDayView->SetVisible(false);
		break;
	}
}

void CRecurrenceDialog::DoOccursGroup(JIndex value)
{
	mOccursCounter->SetActive(value == eOccurs_Count);
	mOccursDateTimeZone->SetActive(value == eOccurs_Until);
}

void CRecurrenceDialog::SetRecurrence(const iCal::CICalendarRecurrence& recur, const iCal::CICalendarTimezone& tzid, bool all_day)
{
	static const int cFreqValueToPopup[] =
	{
		CRecurrenceDialog::eOccurs_Secondly, CRecurrenceDialog::eOccurs_Minutely, CRecurrenceDialog::eOccurs_Hourly,
		CRecurrenceDialog::eOccurs_Daily, CRecurrenceDialog::eOccurs_Weekly, CRecurrenceDialog::eOccurs_Monthly, CRecurrenceDialog::eOccurs_Yearly
	};

	// Set frequency
	mOccursFreq->SetValue(cFreqValueToPopup[recur.GetFreq()]);
	DoOccursFreq(mOccursFreq->GetValue());
	
	// Set interval
	mOccursInterval->SetNumberValue(recur.GetInterval());
	
	// Set count
	if (recur.GetUseCount())
	{
		mOccursGroup->SelectItem(eOccurs_Count);
		mOccursCounter->SetNumberValue(recur.GetCount());
	}
	else if (recur.GetUseUntil())
	{
		mOccursGroup->SelectItem(eOccurs_Until);
		
		// NB the UNTIL value is always UTC, but we want to display it to the user relative to their start time
		
		// Adjust UNTIL to new timezone
		iCal::CICalendarDateTime until(recur.GetUntil());
		if (!until.IsDateOnly())
			until.AdjustTimezone(tzid);

		mOccursDateTimeZone->SetDateTimeZone(until, all_day);
	}
	else
		mOccursGroup->SelectItem(eOccurs_ForEver);
	
	// Set BYxxx items
	SetByMonth(recur);
	SetByMonthDay(recur);
	SetByDay(recur);
	SetBySetPos(recur);
}

void CRecurrenceDialog::SetByMonth(const iCal::CICalendarRecurrence& recur)
{
	// Unset all buttons first
	for(uint32_t i = 0; i < 12; i++)
		mByMonth[i]->SetState(false);

	const std::vector<int32_t>& by_month = recur.GetByMonth();
	for(std::vector<int32_t>::const_iterator iter = by_month.begin(); iter != by_month.end(); iter++)
	{
		if ((*iter >= 1) && (*iter <= 12))
			mByMonth[*iter - 1]->SetState(true);
	}
}

void CRecurrenceDialog::SetByMonthDay(const iCal::CICalendarRecurrence& recur)
{
	// Unset all buttons first
	for(uint32_t i = 0; i < 31; i++)
		mByMonthDay[i]->SetState(false);
	for(uint32_t i = 0; i < 7; i++)
		mByMonthDayLast[i]->SetState(false);

	const std::vector<int32_t>& by_month_day = recur.GetByMonthDay();
	for(std::vector<int32_t>::const_iterator iter = by_month_day.begin(); iter != by_month_day.end(); iter++)
	{
		// NB Cannot handle all negative values, or zero
		if ((*iter >= 1) && (*iter <= 31))
			mByMonthDay[*iter - 1]->SetState(true);
		else if ((*iter >= -7) && (*iter <= -1))
			mByMonthDayLast[-(*iter) - 1]->SetState(true);
	}
}

void CRecurrenceDialog::SetByDay(const iCal::CICalendarRecurrence& recur)
{
	static const int32_t cByDayNumToPopup[] =
	{
		eByDay_2ndLast, eByDay_1stLast, eByDay_Any, eByDay_1st, eByDay_2nd, eByDay_3rd, eByDay_4th
	};

	// Unset all buttons first
	for(uint32_t i = 0; i < 7; i++)
		mByDay[i]->SetState(false);

	// Set the day buttons
	const std::vector<iCal::CICalendarRecurrence::CWeekDayNum>& by_day = recur.GetByDay();
	for(std::vector<iCal::CICalendarRecurrence::CWeekDayNum>::const_iterator iter = by_day.begin(); iter != by_day.end(); iter++)
	{
		if (((*iter).second >= 0) && ((*iter).second <= 6))
			mByDay[(*iter).second]->SetState(true);
	}
	
	// Set the popup
	if (by_day.size())
	{
		// Validate range before setting
		int32_t number = by_day.front().first;
		if ((number >= -2) && (number <= 4))
		{
			mByDayPopup->SetValue(cByDayNumToPopup[number + 2]);
		}
		else
			mByDayPopup->SetValue(eByDay_Any);
	}
}

void CRecurrenceDialog::SetBySetPos(const iCal::CICalendarRecurrence& recur)
{
	// Can only have empty BYSETPOS or single +1 or -1
	mBySetPosPopup->SetValue(eBySetPos_All);
	
	// Set the day buttons
	const std::vector<int32_t>& by_setpos = recur.GetBySetPos();
	if ((by_setpos.size() == 1) && (by_setpos[0] == 1))
		mBySetPosPopup->SetValue(eBySetPos_1st);
	else if ((by_setpos.size() == 1) && (by_setpos[0] == -1))
		mBySetPosPopup->SetValue(eBySetPos_Last);
}

static const iCal::ERecurrence_FREQ cFreqPopupToValue[] = 
{
	iCal::eRecurrence_YEARLY, iCal::eRecurrence_MONTHLY, iCal::eRecurrence_WEEKLY, iCal::eRecurrence_DAILY,
	iCal::eRecurrence_HOURLY, iCal::eRecurrence_MINUTELY, iCal::eRecurrence_SECONDLY
};

void CRecurrenceDialog::GetRecurrence(iCal::CICalendarRecurrence& recur, const iCal::CICalendarTimezone& tzid, bool all_day)
{
	// Create a temp item first (this will have all fields cleared)
	iCal::CICalendarRecurrence temp;
	
	// Set frequency
	temp.SetFreq(cFreqPopupToValue[mOccursFreq->GetValue() - 1]);
	
	// Set interval
	temp.SetInterval(mOccursInterval->GetNumberValue());
	
	// Keep start of week
	temp.SetWeekstart(recur.GetWeekstart());
	
	// Determine end
	if (mOccursGroup->GetSelectedItem() == eOccurs_ForEver)
	{
		// Nothing to add
	}
	else if (mOccursGroup->GetSelectedItem() == eOccurs_Count)
	{
		temp.SetUseCount(true);
		temp.SetCount(mOccursCounter->GetNumberValue());
	}
	else if (mOccursGroup->GetSelectedItem() == eOccurs_Until)
	{
		// NB the UNTIL value is always UTC, but we want to display it to the user relative to their start time,
		// so we must convert from dialog tzid to UTC
		
		// Get value from dialog
		iCal::CICalendarDateTime until;
		mOccursDateTimeZone->GetDateTimeZone(until, all_day);
		
		// Adjust to UTC
		if (!until.IsDateOnly())
			until.AdjustToUTC();

		temp.SetUseUntil(true);
		temp.SetUntil(until);
	}
	
	// Get BYxxx items
	GetByMonth(temp);
	GetByMonthDay(temp);
	GetByDay(temp);
	GetBySetPos(temp);

	// Now set the actual recurrence
	recur = temp;
}

void CRecurrenceDialog::GetByMonth(iCal::CICalendarRecurrence& recur)
{
	// Get each button
	std::vector<int32_t> by_month;
	for(uint32_t i = 0; i < 12; i++)
	{
		if (mByMonth[i]->IsChecked())
			by_month.push_back(i + 1);
	}
	recur.SetByMonth(by_month);
}

void CRecurrenceDialog::GetByMonthDay(iCal::CICalendarRecurrence& recur)
{
	// Get each button
	std::vector<int32_t> by_month_day;
	for(uint32_t i = 0; i < 31; i++)
	{
		if (mByMonthDay[i]->IsChecked())
			by_month_day.push_back(i + 1);
	}
	for(uint32_t i = 0; i < 7; i++)
	{
		if (mByMonthDayLast[i]->IsChecked())
			by_month_day.push_back(-(i + 1));
	}
	recur.SetByMonthDay(by_month_day);
}

static const int32_t cPopupToByDayNum[] =
{
	0, 0, 1, 2, 3, 4, -2, -1
};

void CRecurrenceDialog::GetByDay(iCal::CICalendarRecurrence& recur)
{
	// Get the popup number
	int32_t number = cPopupToByDayNum[mByDayPopup->GetValue()];
	
	// Disable number for some frequencies
	switch(mOccursFreq->GetValue())
	{
	case eOccurs_Yearly:
	case eOccurs_Monthly:
		break;
	default:
		number = 0;
		break;
	}

	// Get each button
	std::vector<iCal::CICalendarRecurrence::CWeekDayNum> by_day;
	for(uint32_t i = 0; i < 7; i++)
	{
		if (mByDay[i]->IsChecked())
			by_day.push_back(iCal::CICalendarRecurrence::CWeekDayNum(number, static_cast<iCal::CICalendarDateTime::EDayOfWeek>(i)));
	}
	recur.SetByDay(by_day);

}

void CRecurrenceDialog::GetBySetPos(iCal::CICalendarRecurrence& recur)
{
	// Can only have empty BYSETPOS or single +1 or -1
	std::vector<int32_t> by_setpos;
	switch(mBySetPosPopup->GetValue())
	{
	case eBySetPos_All:
	default:
		// Leave it empty
		break;
	case eBySetPos_1st:
		by_setpos.push_back(1);
		break;
	case eBySetPos_Last:
		by_setpos.push_back(-1);
		break;
	}
	recur.SetBySetPos(by_setpos);
}

bool CRecurrenceDialog::PoseDialog(iCal::CICalendarRecurrence& recur, const iCal::CICalendarTimezone& tzid, bool all_day)
{
	bool result = false;

	// Create the dialog
	CRecurrenceDialog* dlog = new CRecurrenceDialog(JXGetApplication());
	dlog->OnCreate();
	dlog->SetRecurrence(recur, tzid, all_day);

	// Test for OK
	if (dlog->DoModal(false) == kDialogClosed_OK)
	{
		dlog->GetRecurrence(recur, tzid, all_day);
		dlog->Close();
		result = true;
	}

	return result;
}
