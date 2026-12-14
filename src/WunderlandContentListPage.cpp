// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <w32std.h>
#include "WunderlandAppList.h"
#include "WunderlandContentListPage.h"
#include "WunderlandDrawUtils.h"

CWunderlandContentListPage* CWunderlandContentListPage::NewL(const CCoeControl& aParent)
    {
    CWunderlandContentListPage* self = new (ELeave) CWunderlandContentListPage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandContentListPage::CWunderlandContentListPage()
    {
    }

void CWunderlandContentListPage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iTitle = KNullDesC().AllocL();
    iList = CWunderlandAppList::NewL(*this);
    }

CWunderlandContentListPage::~CWunderlandContentListPage()
    {
    delete iList;
    delete iTitle;
    }

CWunderlandAppList& CWunderlandContentListPage::List() const
    {
    return *iList;
    }

void CWunderlandContentListPage::SetTitleL(const TDesC& aTitle)
    {
    HBufC* title = aTitle.AllocL();
    delete iTitle;
    iTitle = title;
    DrawDeferred();
    }

TInt CWunderlandContentListPage::Count() const
    {
    return iList->Count();
    }

TInt CWunderlandContentListPage::Highlighted() const
    {
    return iList->Highlighted();
    }

void CWunderlandContentListPage::SetHighlighted(TInt aIndex)
    {
    iList->SetHighlighted(aIndex);
    }

TBool CWunderlandContentListPage::MoveHighlight(TInt aDelta)
    {
    return iList->MoveHighlight(aDelta);   // also retries a failed page at the end
    }

TRect CWunderlandContentListPage::HeaderRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TSize(rect.Width(), WunderlandDraw::PageHeaderHeight()));
    }

void CWunderlandContentListPage::SizeChanged()
    {
    if (!iList)
        {
        return;
        }
    const TRect rect(Rect());
    iList->SetRect(TRect(rect.iTl.iX, HeaderRect().iBr.iY, rect.iBr.iX, rect.iBr.iY));
    }

TInt CWunderlandContentListPage::CountComponentControls() const
    {
    return iList ? 1 : 0;
    }

CCoeControl* CWunderlandContentListPage::ComponentControl(TInt aIndex) const
    {
    return aIndex == 0 ? iList : NULL;
    }

void CWunderlandContentListPage::Draw(const TRect& /*aRect*/) const
    {
    // The list covers the rest
    WunderlandDraw::DrawPageHeader(SystemGc(), HeaderRect(), *iTitle);
    }
