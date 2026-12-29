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

#include "CNewComponentRepeat.h"

#include "CDateTimeZoneSelect.h"
#include "CDivider.h"
#include "CNewEventDialog.h"
#include "CNewToDoDialog.h"
#include "CNewEventTiming.h"
#include "CNewToDoTiming.h"
#include "CNumberEdit.h"
#include "CRecurrenceDialog.h"
#include "CTabController.h"

#include "CICalendarDuration.h"
#include "CICalendar.h"
#include "CICalendarRecurrence.h"
#include "CICalendarRecurrenceSet.h"

#include "TPopupMenu.h"

#include <JXFlatRect.h>
#include <JXRadioGroup.h>
#include <JXStaticText.h>
#include <JXTextCheckbox.h>
#include <JXTextRadioButton.h>
#include <JXTextButton.h>
#include <JXWindow.h>

#include <cassert>

#pragma mark -

void CNewComponentRepeat::OnCreate()
{
	// Get UI items
// begin JXLayout1

    mRepeats =
        new JXTextCheckbox("Repeats", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(10,80),JXWidget::ScaleLayoutSpan(10,20));
    assert( mRepeats != NULL );

    CDivider* obj1 =
        new CDivider(this,
                    JXWidget::kHElastic, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(88),JXWidget::ScaleLayout(20), JXWidget::ScaleLayoutSpan(88,402),JXWidget::ScaleLayoutSpan(20,2));
    assert( obj1 != NULL );

    mRepeatsTabs =
        new CTabController(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(10,480),JXWidget::ScaleLayoutSpan(30,140));
    assert( mRepeatsTabs != NULL );

// end JXLayout1

	mRepeatSimpleItems = new CNewComponentRepeatSimple(mRepeatsTabs->GetCardEnclosure(), JXWidget::kFixedLeft, JXWidget::kFixedTop, 0, 0, ScaleLayout(500), ScaleLayout(120));
	mRepeatsTabs->AppendCard(mRepeatSimpleItems, "Simple");
	mRepeatAdvancedItems = new CNewComponentRepeatAdvanced(mRepeatsTabs->GetCardEnclosure(), JXWidget::kFixedLeft, JXWidget::kFixedTop, 0, 0, ScaleLayout(500), ScaleLayout(120));
	mRepeatsTabs->AppendCard(mRepeatAdvancedItems, "Advanced");
	mRepeatComplexItems = new CNewComponentRepeatComplex(mRepeatsTabs->GetCardEnclosure(), JXWidget::kFixedLeft, JXWidget::kFixedTop, 0, 0, ScaleLayout(500), ScaleLayout(120));
	mRepeatsTabs->AppendCard(mRepeatComplexItems, "Complex");

	// Listen to some controls
	ListenTo(mRepeats);
	ListenTo(mRepeatsTabs);
	ListenTo(mRepeatSimpleItems->mOccursGroup);
	ListenTo(mRepeatAdvancedItems->mOccursEdit);
	
	// Init controls
	DoRepeat(false);
	DoRepeatTab(eOccurs_Simple);
	DoOccursGroup(eOccurs_ForEver);
}

// Respond to clicks in the icon buttons
void CNewComponentRepeat::Receive(JBroadcaster* sender, const Message& message)
{
	if (message.Is(JXCheckbox::kPushed))
	{
		if (sender == mRepeats)
		{
			DoRepeat(mRepeats->IsChecked());
			return;
		}
	}
	else if (message.Is(JXRadioGroup::kSelectionChanged))
	{
		const JXRadioGroup::SelectionChanged* radio_sel = dynamic_cast<const JXRadioGroup::SelectionChanged*>(&message);
		if (!radio_sel) return;
		JIndex index = radio_sel->GetID();
		if (sender == mRepeatsTabs)
			DoRepeatTab(index);
		else if (sender == mRepeatSimpleItems->mOccursGroup)
			DoOccursGroup(index);
		return;
	}
	else if (message.Is(JXButton::kPushed))
	{
		if (sender == mRepeatAdvancedItems->mOccursEdit)
		{
			DoOccursEdit();
			return;
		}
	}
}

const CNewTimingPanel* CNewComponentRepeat::GetTimingPanel() const
{
	// Look for parent item
	const CModelessDialog* dlg = dynamic_cast<const CModelessDialog*>(GetWindow()->GetDirector());

	if (dynamic_cast<const CNewEventDialog*>(dlg))
		return static_cast<const CNewEventDialog*>(dlg)->GetTimingPanel();
	else if (dynamic_cast<const CNewToDoDialog*>(dlg))
		return static_cast<const CNewToDoDialog*>(dlg)->GetTimingPanel();
	else
		return NULL;
}

void CNewComponentRepeat::DoRepeat(bool repeat)
{
	mRepeatsTabs->SetActive(repeat);
}

void CNewComponentRepeat::DoRepeatTab(JIndex value)
{
	switch(value)
	{
	case eOccurs_Simple:
		break;
	case eOccurs_Advanced:
		// Set description to advanced item
		mRepeatAdvancedItems->mOccursDescription->SetText(mAdvancedRecur.GetUIDescription());
		break;
	case eOccurs_Complex:
		// Set description to complex item
		mRepeatComplexItems->mOccursDescription->SetText(mComplexDescription);
		break;
	}
}

void CNewComponentRepeat::DoOccursGroup(JIndex value)
{
	mRepeatSimpleItems->mOccursCounter->SetActive(value == eOccurs_Count);
	mRepeatSimpleItems->mOccursDateTimeZone->SetActive(value == eOccurs_Until);
}

void CNewComponentRepeat::DoOccursEdit()
{
	// Get tzid set in the start
	iCal::CICalendarTimezone tzid;
	GetTimingPanel()->GetTimezone(tzid);

	bool all_day = GetTimingPanel()->GetAllDay();

	// Edit the stored recurrence item
	iCal::CICalendarRecurrence	temp(mAdvancedRecur);
	
	if (CRecurrenceDialog::PoseDialog(temp, tzid, all_day))
	{
		mAdvancedRecur = temp;

		// Update description
		mRepeatAdvancedItems->mOccursDescription->SetText(mAdvancedRecur.GetUIDescription());
	}
}

void CNewComponentRepeat::SetEvent(const iCal::CICalendarVEvent& vevent, const iCal::CICalendarComponentExpanded* expanded)
{
	// Set recurrence
	SetRecurrence(vevent.GetRecurrenceSet());
}

void CNewComponentRepeat::SetToDo(const iCal::CICalendarVToDo& vtodo, const iCal::CICalendarComponentExpanded* expanded)
{
	// Set recurrence
	//SetRecurrence(vtodo.GetRecurrenceSet());
}

void CNewComponentRepeat::SetRecurrence(const iCal::CICalendarRecurrenceSet* recurs)
{
	static const int cFreqValueToPopup[] =
	{
		CNewComponentRepeat::eOccurs_Secondly, CNewComponentRepeat::eOccurs_Minutely, CNewComponentRepeat::eOccurs_Hourly,
		CNewComponentRepeat::eOccurs_Daily, CNewComponentRepeat::eOccurs_Weekly, CNewComponentRepeat::eOccurs_Monthly, CNewComponentRepeat::eOccurs_Yearly
	};

	// See whether it is simple enough that we can handle it
	if ((recurs != NULL) && recurs->HasRecurrence())
	{
		if (recurs->IsSimpleUI())
		{
			const iCal::CICalendarRecurrence* recur = recurs->GetUIRecurrence();

			// Is repeating
			mRepeats->SetState(true);
			mRepeatsTabs->SelectItem(eOccurs_Simple);
			mRepeatsTabs->ShowCard(eOccurs_Simple);

			// Set frequency
			mRepeatSimpleItems->mOccursFreq->SetValue(cFreqValueToPopup[recur->GetFreq()]);
			
			// Set interval
			mRepeatSimpleItems->mOccursInterval->SetNumberValue(recur->GetInterval());
			
			// Set count
			if (recur->GetUseCount())
			{
				mRepeatSimpleItems->mOccursGroup->SelectItem(eOccurs_Count);
				mRepeatSimpleItems->mOccursCounter->SetNumberValue(recur->GetCount());
			}
			else if (recur->GetUseUntil())
			{
				mRepeatSimpleItems->mOccursGroup->SelectItem(eOccurs_Until);
				
				// NB the UNTIL value is always UTC, but we want to display it to the user relative to their start time
				
				// Get tzid set in the start
				iCal::CICalendarTimezone tzid;
				GetTimingPanel()->GetTimezone(tzid);

				// Adjust UNTIL to new timezone
				iCal::CICalendarDateTime until(recur->GetUntil());
				if (!until.IsDateOnly())
					until.AdjustTimezone(tzid);

				mRepeatSimpleItems->mOccursDateTimeZone->SetDateTimeZone(until, GetTimingPanel()->GetAllDay());
			}
			else
				mRepeatSimpleItems->mOccursGroup->SelectItem(eOccurs_ForEver);
			
			// Always remove the complex tab as user cannot create a complex item
			mRepeatsTabs->DeactivateCard(eOccurs_Complex);
			return;
		}
		else if (recurs->IsAdvancedUI())
		{
			const iCal::CICalendarRecurrence* recur = recurs->GetUIRecurrence();

			// Cache the value we will be editing
			mAdvancedRecur = *recur;
			
			// Is repeating
			mRepeats->SetState(true);
			mRepeatsTabs->SelectItem(eOccurs_Advanced);
			mRepeatsTabs->ShowCard(eOccurs_Advanced);
			
			// Always remove the complex tab as user cannot create a complex item
			mRepeatsTabs->DeactivateCard(eOccurs_Complex);
			
			return;
		}
		
		// Fall through to here => complex rule
		mComplexDescription = recurs->GetUIDescription();

		// Is repeating
		mRepeats->SetState(true);
		mRepeatsTabs->SelectItem(eOccurs_Complex);
		mRepeatsTabs->ShowCard(eOccurs_Complex);
				
	}
	else
	{
		// Is not repeating
		mRepeats->SetState(false);
		mRepeatsTabs->SelectItem(eOccurs_Simple);
		mRepeatsTabs->ShowCard(eOccurs_Simple);
		
		// Always remove the complex tab as user cannot create a complex item
		mRepeatsTabs->DeactivateCard(eOccurs_Complex);
	}
}

void CNewComponentRepeat::GetEvent(iCal::CICalendarVEvent& vevent)
{
	// Do recurrence items
	// NB in complex mode we do not change the existing set
	iCal::CICalendarRecurrenceSet recurs;
	if (GetRecurrence(recurs))
	{
		// Keep the deleted instances
		if (recurs.HasRecurrence() && (vevent.GetRecurrenceSet() != NULL))
			recurs.SetExdates(vevent.GetRecurrenceSet()->GetExdates());
		vevent.EditRecurrenceSet(recurs);
	}
}

void CNewComponentRepeat::GetToDo(iCal::CICalendarVToDo& vtodo)
{
	// Do recurrence items
	// NB in complex mode we do not change the existing set
	//iCal::CICalendarRecurrenceSet recurs;
	//if (GetRecurrence(recurs))
	//	vtodo.EditRecurrenceSet(recurs);
}

static const iCal::ERecurrence_FREQ cFreqPopupToValue[] = 
{
	iCal::eRecurrence_YEARLY, iCal::eRecurrence_MONTHLY, iCal::eRecurrence_WEEKLY, iCal::eRecurrence_DAILY,
	iCal::eRecurrence_HOURLY, iCal::eRecurrence_MINUTELY, iCal::eRecurrence_SECONDLY
};

bool CNewComponentRepeat::GetRecurrence(iCal::CICalendarRecurrenceSet& recurs)
{
	// Only if repeating enabled
	if (!mRepeats->IsChecked())
		return true;
	
	// Do not do anything to existing recurrence if complex mode
	if (mRepeatsTabs->GetSelectedItem() == eOccurs_Complex)
		return false;
	
	// Get simple/advanced data
	if (mRepeatsTabs->GetSelectedItem() == eOccurs_Simple)
	{
		// Simple mode means we only do a single RRULE
		iCal::CICalendarRecurrence recur;
		
		// Set frequency
		recur.SetFreq(cFreqPopupToValue[mRepeatSimpleItems->mOccursFreq->GetValue() - 1]);
		
		// Set interval
		recur.SetInterval(mRepeatSimpleItems->mOccursInterval->GetNumberValue());
		
		// Determine end
		if (mRepeatSimpleItems->mOccursGroup->GetSelectedItem() == eOccurs_ForEver)
		{
			// Nothing to add
		}
		else if (mRepeatSimpleItems->mOccursGroup->GetSelectedItem() == eOccurs_Count)
		{
			recur.SetUseCount(true);
			recur.SetCount(mRepeatSimpleItems->mOccursCounter->GetNumberValue());
		}
		else if (mRepeatSimpleItems->mOccursGroup->GetSelectedItem() == eOccurs_Until)
		{
			// NB the UNTIL value is always UTC, but we want to display it to the user relative to their start time,
			// so we must convert from dialog tzid to UTC
			
			// Get value from dialog
			iCal::CICalendarDateTime until;
			mRepeatSimpleItems->mOccursDateTimeZone->GetDateTimeZone(until, GetTimingPanel()->GetAllDay());
			
			// Adjust to UTC
			if (!until.IsDateOnly())
				until.AdjustToUTC();

			recur.SetUseUntil(true);
			recur.SetUntil(until);
		}
		
		// Now add recurrence
		recurs.Add(recur);
	}
	else
		// Just add advanced item
		recurs.Add(mAdvancedRecur);
	
	return true;
}

void CNewComponentRepeat::SetReadOnly(bool read_only)
{
	mReadOnly = read_only;

	mRepeats->SetActive(!read_only);
	mRepeatsTabs->SetActive(!read_only && mRepeats->IsChecked());
}

#pragma mark ______________________________CNewComponentRepeatSimple

void CNewComponentRepeatSimple::OnCreate()
{
// begin JXLayout2

    JXStaticText* obj1 =
        new JXStaticText("Every:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(5,47),JXWidget::ScaleLayoutSpan(5,20));
    assert( obj1 != NULL );

    mOccursInterval =
        new CNumberEdit(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(55),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(55,70),JXWidget::ScaleLayoutSpan(5,20));
    assert( mOccursInterval != NULL );

    mOccursFreq =
        new HPopupMenu("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(135),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(135,110),JXWidget::ScaleLayoutSpan(5,20));
    assert( mOccursFreq != NULL );

    mOccursGroup =
        new JXRadioGroup(this,
                    JXWidget::kHElastic, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(30), JXWidget::ScaleLayoutSpan(5,80),JXWidget::ScaleLayoutSpan(30,85));
    assert( mOccursGroup != NULL );
    mOccursGroup->SetBorderWidth(0);

    mOccursForEver =
        new JXTextRadioButton(1, "For Ever", mOccursGroup,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayoutSpan(5,0),JXWidget::ScaleLayoutSpan(30,0), JXWidget::ScaleLayoutSpan(5,80),JXWidget::ScaleLayoutSpan(30,20));
    assert( mOccursForEver != NULL );

    mOccursCount =
        new JXTextRadioButton(2, "For:", mOccursGroup,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayoutSpan(5,0),JXWidget::ScaleLayoutSpan(30,30), JXWidget::ScaleLayoutSpan(5,70),JXWidget::ScaleLayoutSpan(60,20));
    assert( mOccursCount != NULL );

    mOccursUntil =
        new JXTextRadioButton(3, "Until:", mOccursGroup,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayoutSpan(5,0),JXWidget::ScaleLayoutSpan(30,60), JXWidget::ScaleLayoutSpan(5,70),JXWidget::ScaleLayoutSpan(90,20));
    assert( mOccursUntil != NULL );

    mOccursCounter =
        new CNumberEdit(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(75),JXWidget::ScaleLayout(60), JXWidget::ScaleLayoutSpan(75,70),JXWidget::ScaleLayoutSpan(60,20));
    assert( mOccursCounter != NULL );

    JXStaticText* obj2 =
        new JXStaticText("time(s)", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(150),JXWidget::ScaleLayout(65), JXWidget::ScaleLayoutSpan(150,47),JXWidget::ScaleLayoutSpan(65,20));
    assert( obj2 != NULL );

    mOccursDateTimeZone =
        new CDateTimeZoneSelect(this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(75),JXWidget::ScaleLayout(85), JXWidget::ScaleLayoutSpan(75,400),JXWidget::ScaleLayoutSpan(85,30));
    assert( mOccursDateTimeZone != NULL );

// end JXLayout2

	mOccursInterval->OnCreate(1, 0x7FFFFFFF);
	mOccursFreq->SetMenuItems("Year(s) %r | Month(s) %r | Week(s) %r | Day(s) %r | Hour(s) %r | Minute(s) %r | Second(s) %r");
	mOccursFreq->SetValue(CNewComponentRepeat::eOccurs_Daily);
	mOccursCounter->OnCreate(1, 0x7FFFFFFF);
	mOccursDateTimeZone->OnCreate();
}

#pragma mark ______________________________CNewComponentRepeatAdvanced

void CNewComponentRepeatAdvanced::OnCreate()
{
// begin JXLayout3

    JXStaticText* obj1 =
        new JXStaticText("Description:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(10,80),JXWidget::ScaleLayoutSpan(5,20));
    assert( obj1 != NULL );

    mOccursDescription =
        new JXStaticText("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(90),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(90,380),JXWidget::ScaleLayoutSpan(5,40));
    assert( mOccursDescription != NULL );

    mOccursEdit =
        new JXTextButton("Edit...", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(368),JXWidget::ScaleLayout(56), JXWidget::ScaleLayoutSpan(368,80),JXWidget::ScaleLayoutSpan(56,25));
    assert( mOccursEdit != NULL );
    mOccursEdit->SetFontSize(10);

// end JXLayout3
}

#pragma mark ______________________________CNewComponentRepeatComplex

void CNewComponentRepeatComplex::OnCreate()
{
// begin JXLayout4

    JXStaticText* obj1 =
        new JXStaticText("Description:", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(10,80),JXWidget::ScaleLayoutSpan(5,20));
    assert( obj1 != NULL );

    mOccursDescription =
        new JXStaticText("", this,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(90),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(90,380),JXWidget::ScaleLayoutSpan(5,40));
    assert( mOccursDescription != NULL );

// end JXLayout4
}
