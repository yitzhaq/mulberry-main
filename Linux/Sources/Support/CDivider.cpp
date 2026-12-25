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


// CDivider.cpp - UI widget that implements a 3D divider

#include "CDivider.h"

#include "StPenState.h"

#include <JXWindowPainter.h>
#include <JXColormap.h>

CDivider::CDivider(JXContainer* enclosure,
			   const HSizingOption hSizing, const VSizingOption vSizing,
			   const JCoordinate x, const JCoordinate y,
			   const JCoordinate w, const JCoordinate h)
	: JXFlatRect(enclosure, hSizing, vSizing, x,y, w,h)
{
}

// Drawn as contents, not as a border, so that a divider scaled wider than its two lines has the background behind them
void CDivider::Draw(JXWindowPainter& p, const JRect& rect)
{
	StPenState save(&p);

	JRect actual_rect(GetAperture());
	bool vertical = actual_rect.height() > actual_rect.width();

	// Centre the two lines across the divider
	if (vertical)
		actual_rect.left += (actual_rect.width() - 2) / 2;
	else
		actual_rect.top += (actual_rect.height() - 2) / 2;

	// Line #1
	p.SetPenColor(p.GetColormap()->GetInactiveLabelColor());
	p.Line(actual_rect.left,
			actual_rect.top,
			vertical ? actual_rect.left : actual_rect.right - 1,
			vertical ? actual_rect.bottom - 1 : actual_rect.top);

	// Line #2
	p.SetPenColor(p.GetColormap()->GetWhiteColor());
	p.Line(actual_rect.left + (vertical ? 1 : 0),
			actual_rect.top + (vertical ? 0 : 1),
			vertical ? actual_rect.left + 1 : actual_rect.right - 1,
			vertical ? actual_rect.bottom - 1 : actual_rect.top + 1);
}
