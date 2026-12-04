#include <gdi.h>
#include <w32std.h>
#include "WunderlandAccountPage.h"

CWunderlandAccountPage* CWunderlandAccountPage::NewL(const CCoeControl& aParent)
    {
    CWunderlandAccountPage* self = new (ELeave) CWunderlandAccountPage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

void CWunderlandAccountPage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    }

TInt CWunderlandAccountPage::Count() const
    {
    return 0;
    }

TInt CWunderlandAccountPage::Highlighted() const
    {
    return -1;
    }

void CWunderlandAccountPage::SetHighlighted(TInt /*aIndex*/)
    {
    }

TBool CWunderlandAccountPage::MoveHighlight(TInt /*aDelta*/)
    {
    return EFalse;
    }

void CWunderlandAccountPage::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KRgbWhite);
    gc.DrawRect(Rect());
    }
