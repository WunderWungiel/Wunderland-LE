// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <w32std.h>
#include "WunderlandCategoryList.h"
#include "WunderlandChoicePage.h"
#include "WunderlandDrawUtils.h"

CWunderlandChoicePage* CWunderlandChoicePage::NewL(const CCoeControl& aParent)
    {
    CWunderlandChoicePage* self = new (ELeave) CWunderlandChoicePage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandChoicePage::CWunderlandChoicePage()
    : iChoice(ETrue)
    {
    }

void CWunderlandChoicePage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iTitle = KNullDesC().AllocL();
    iList = CWunderlandCategoryList::NewL(*this);
    iList->SetObserver(this);
    iList->SetChoiceMode(ETrue);
    iList->SetRetryObserver(this);
    }

CWunderlandChoicePage::~CWunderlandChoicePage()
    {
    delete iList;
    delete iTitle;
    }

void CWunderlandChoicePage::ResetL(const TDesC& aTitle, const TDesC& aHeading)
    {
    HBufC* title = aTitle.AllocL();
    delete iTitle;
    iTitle = title;
    iList->SetTitleL(aHeading);
    iList->Reset();
    DrawDeferred();
    }

void CWunderlandChoicePage::AppendL(const TDesC& aName, const TDesC& aDetail)
    {
    // The plain look: the list's non-choice rows, without their "»"
    iList->AppendL(aName, aDetail, iChoice ? 0 : CWunderlandCategoryList::ERowNoChevron);
    }

void CWunderlandChoicePage::SetChoiceMode(TBool aChoice)
    {
    iChoice = aChoice;
    iList->SetChoiceMode(aChoice);
    if (!aChoice)
        {
        iList->SetChosen(-1);
        }
    DrawDeferred();
    }

void CWunderlandChoicePage::SetStatusL(const TDesC& aText, TBool aRetry)
    {
    iList->SetStatusL(aText, aRetry);
    }

TBool CWunderlandChoicePage::CanRetry() const
    {
    return iList->CanRetry();
    }

void CWunderlandChoicePage::SetRetryObserver(MWunderlandRetryObserver* aObserver)
    {
    iRetryObserver = aObserver;
    }

// A tap on the list's retry status: passed on as this page's
void CWunderlandChoicePage::HandleRetryL(CCoeControl& /*aPage*/)
    {
    if (iRetryObserver)
        {
        iRetryObserver->HandleRetryL(*this);
        }
    }

void CWunderlandChoicePage::SetChosen(TInt aIndex)
    {
    iList->SetChosen(aIndex);
    iList->SetHighlighted(aIndex);
    }

TInt CWunderlandChoicePage::Count() const
    {
    return iList->Count();
    }

TInt CWunderlandChoicePage::Highlighted() const
    {
    return iList->Highlighted();
    }

void CWunderlandChoicePage::SetHighlighted(TInt aIndex)
    {
    iList->SetHighlighted(aIndex);
    }

TBool CWunderlandChoicePage::MoveHighlight(TInt aDelta)
    {
    return iList->MoveHighlight(aDelta);
    }

TRect CWunderlandChoicePage::HeaderRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TSize(rect.Width(), WunderlandDraw::PageHeaderHeight()));
    }

// The header's height follows the layout font, which always comes with a SetRect().
void CWunderlandChoicePage::SizeChanged()
    {
    if (iList)
        {
        const TRect rect(Rect());
        iList->SetRect(TRect(rect.iTl.iX, HeaderRect().iBr.iY, rect.iBr.iX, rect.iBr.iY));
        }
    }

TInt CWunderlandChoicePage::CountComponentControls() const
    {
    return iList ? 1 : 0;
    }

CCoeControl* CWunderlandChoicePage::ComponentControl(TInt aIndex) const
    {
    return aIndex == 0 ? iList : NULL;
    }

void CWunderlandChoicePage::HandleControlEventL(CCoeControl* aControl, TCoeEvent aEventType)
    {
    if (aControl == iList && aEventType == EEventStateChanged)
        {
        ReportEventL(EEventStateChanged);   // a tapped row
        }
    }

void CWunderlandChoicePage::Draw(const TRect& /*aRect*/) const
    {
    WunderlandDraw::DrawPageHeader(SystemGc(), HeaderRect(), *iTitle);   // the list draws the rest
    }
