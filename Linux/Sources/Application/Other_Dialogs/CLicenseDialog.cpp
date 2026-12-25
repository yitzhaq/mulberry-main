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


// CLicenseDialog.cpp : implementation file
//


#include "CLicenseDialog.h"
#include "CTextDisplay.h"

#include "LicenseText.txt"

#include "HResourceMap.h"

#include <JXWindow.h>
#include <JXUpRect.h>
#include <JXColormap.h>
#include <JXStaticText.h>
#include <JXTextButton.h>
#include <JXImageWidget.h>

#include <jXGlobals.h>

#include <cassert>

/////////////////////////////////////////////////////////////////////////////
// CLicenseDialog dialog


CLicenseDialog::CLicenseDialog(JXDirector* supervisor)
	: CDialogDirector(supervisor)
{
	mOKBtn = NULL;
	mCancelBtn = NULL;
	mLicenseText = NULL;
	mLogo = NULL;
}

void CLicenseDialog::OnCreate()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(355),JXWindow::ScaleLayout(320), "");
    assert( window != NULL );
    SetWindow(window);

    JXUpRect* obj1 =
        new JXUpRect(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(0),JXWidget::ScaleLayout(0), JXWidget::ScaleLayoutSpan(0,355),JXWidget::ScaleLayoutSpan(0,320));
    assert( obj1 != NULL );

    mOKBtn =
        new JXTextButton("I Agree", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(265),JXWidget::ScaleLayout(285), JXWidget::ScaleLayoutSpan(265,70),JXWidget::ScaleLayoutSpan(285,25));
    assert( mOKBtn != NULL );
    mOKBtn->SetShortcuts("^M");

    mCancelBtn =
        new JXTextButton("Cancel", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(175),JXWidget::ScaleLayout(285), JXWidget::ScaleLayoutSpan(175,70),JXWidget::ScaleLayoutSpan(285,25));
    assert( mCancelBtn != NULL );
    mCancelBtn->SetShortcuts("^[");

    mLicenseText =
        new CTextDisplay(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(130), JXWidget::ScaleLayoutSpan(10,335),JXWidget::ScaleLayoutSpan(130,140));
    assert( mLicenseText != NULL );

    JXStaticText* obj2 =
        new JXStaticText("Demo License", obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(115), JXWidget::ScaleLayoutSpan(5,85),JXWidget::ScaleLayoutSpan(115,15));
    assert( obj2 != NULL );
    obj2->SetFontSize(10);
    const JFontStyle obj2_style(kTrue, kFalse, 0, kFalse, (GetColormap())->GetBlackColor());
    obj2->SetFontStyle(obj2_style);

    mLogo =
        new JXImageWidget(obj1,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(5),JXWidget::ScaleLayout(5), JXWidget::ScaleLayoutSpan(5,260),JXWidget::ScaleLayoutSpan(5,100));
    assert( mLogo != NULL );

// end JXLayout

	window->SetTitle("Mulberry Demo License");
	mLogo->SetImage(bmpFromResource(IDB_LOGO, mLogo), kTrue);
	SetButtons(mOKBtn, mCancelBtn);

	mLicenseText->SetText(cLicenseText);

}
