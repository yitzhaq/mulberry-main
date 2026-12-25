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


// CMenuTable.cpp - UI widget that implements a menu in the menu bar

#include "CMenuTable.h"

#include "CIconLoader.h"

#include <JXImage.h>
#include <JXTextMenuData.h>
#include <JXWindowPainter.h>

void CMenuTable::TableDrawCell(JPainter& p, const JPoint& cell, const JRect& origRect)
{
	if (cell.x == kImageColumnIndex)
		{
		// Look for image ID
		JIndex imageID;
		if (itsTextMenuData->GetImageID(cell.y, &imageID))
			{
			// The image is actually an icon id and we load the real icon here
			JXImage* image = CIconLoader::GetIcon(imageID, this, kIconSize, 0x00CCCCCC, itsTextMenuData->IsEnabled(cell.y) ? CIconLoader::eNormal : CIconLoader::eDisabled);
			p.Image(*image, image->GetBounds(), AdjustRectForSeparator(cell.y, origRect));
			return;
			}
		}

	// Do inherited
	JXTextMenuTable::TableDrawCell(p, cell, origRect);
}
