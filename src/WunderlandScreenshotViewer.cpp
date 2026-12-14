// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <aknutils.h>
#include <fbs.h>
#include <gdi.h>
#include <w32std.h>
#include "WunderlandDrawUtils.h"
#include "WunderlandItemPage.h"
#include "WunderlandScreenshotViewer.h"

using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    const TInt KCounterPad = 6;        // above and below "2 / 5"
    const TInt KSwipe = 40;            // sideways movement that turns a touch into a swipe
    const TInt KFontPercent = 90;      // of the secondary font

    using WunderlandDraw::KLoadingText;
    _LIT(KCounterFormat, "%d / %d");

    const TRgb KBackColor()    { return KRgbBlack; }
    const TRgb KCounterColor() { return TRgb(0xC8, 0xC8, 0xC8); }
    }

CWunderlandScreenshotViewer* CWunderlandScreenshotViewer::NewL(const CCoeControl& aParent,
                                                               const CWunderlandItemPage& aPage)
    {
    CWunderlandScreenshotViewer* self = new (ELeave) CWunderlandScreenshotViewer(aPage);
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandScreenshotViewer::CWunderlandScreenshotViewer(const CWunderlandItemPage& aPage)
    : iPage(aPage)
    {
    }

void CWunderlandScreenshotViewer::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iFont.Update(EAknLogicalFontSecondaryFont, KFontPercent, EFalse);   // else the plain layout font
    }

CWunderlandScreenshotViewer::~CWunderlandScreenshotViewer()
    {
    Reset();
    iFont.Close();
    }

void CWunderlandScreenshotViewer::Reset()
    {
    for (TInt i = 0; i < KMaxShots; ++i)
        {
        delete iShots[i];
        iShots[i] = NULL;
        delete iShotMasks[i];
        iShotMasks[i] = NULL;
        }
    iCurrent = 0;
    }

TInt CWunderlandScreenshotViewer::Count() const
    {
    const TInt count = iPage.ScreenshotCount();
    return count < KMaxShots ? count : KMaxShots;
    }

void CWunderlandScreenshotViewer::SetCurrent(TInt aIndex)
    {
    if (aIndex >= Count())
        {
        aIndex = Count() - 1;
        }
    if (aIndex < 0)
        {
        aIndex = 0;
        }
    iCurrent = aIndex;
    DrawDeferred();
    }

TInt CWunderlandScreenshotViewer::Current() const
    {
    return iCurrent;
    }

TBool CWunderlandScreenshotViewer::Move(TInt aDelta)
    {
    const TInt target = iCurrent + aDelta;
    if (target < 0 || target >= Count())
        {
        return EFalse;
        }
    SetCurrent(target);
    return ETrue;
    }

// ---------------------------------------------------------------------------
// Images

TSize CWunderlandScreenshotViewer::IconSize(TInt /*aRow*/, const TSize& aImageSize) const
    {
    return WunderlandDraw::FitSize(aImageSize, ImageRect().Size());
    }

void CWunderlandScreenshotViewer::SetIcon(TInt aRow, CFbsBitmap* aBitmap, CFbsBitmap* aMask)
    {
    if (aRow < 0 || aRow >= KMaxShots || !aBitmap)
        {
        delete aBitmap;
        delete aMask;
        return;
        }
    delete iShots[aRow];
    iShots[aRow] = aBitmap;
    delete iShotMasks[aRow];
    iShotMasks[aRow] = aMask;
    if (aRow == iCurrent)
        {
        DrawDeferred();
        }
    }

TInt CWunderlandScreenshotViewer::FirstVisible() const
    {
    return iCurrent;
    }

// ---------------------------------------------------------------------------
// Layout and drawing

TRect CWunderlandScreenshotViewer::CounterRect() const
    {
    const TRect rect(Rect());
    const TInt h = iFont.Font()->HeightInPixels() + 2 * Px(KCounterPad);
    return TRect(rect.iTl.iX, rect.iBr.iY - h, rect.iBr.iX, rect.iBr.iY);
    }

TRect CWunderlandScreenshotViewer::ImageRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TPoint(rect.iBr.iX, CounterRect().iTl.iY));
    }

void CWunderlandScreenshotViewer::SizeChanged()
    {
    iFont.Update(EAknLogicalFontSecondaryFont, KFontPercent, EFalse);   // follows the layout
    // Screenshots loaded for the old size are stretched to the new one
    }

void CWunderlandScreenshotViewer::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    const TRect rect(Rect());
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KBackColor());
    gc.DrawRect(rect);

    const TRect area(ImageRect());
    const CFbsBitmap* bitmap = iShots[iCurrent];
    const CFbsBitmap* mask = iShotMasks[iCurrent];
    if (!bitmap)
        {
        iPage.Thumbnail(iCurrent, bitmap, mask);   // stretched until the big one is in
        }
    if (bitmap)
        {
        const TSize size(WunderlandDraw::FitSize(bitmap->SizeInPixels(), area.Size()));
        const TPoint tl(area.iTl.iX + (area.Width() - size.iWidth) / 2,
                        area.iTl.iY + (area.Height() - size.iHeight) / 2);
        WunderlandDraw::DrawImage(gc, bitmap, mask, TRect(tl, size));
        }
    else
        {
        WunderlandDraw::DrawStatusText(gc, area, KLoadingText);
        }

    const TInt count = Count();
    if (count > 0)
        {
        TBuf<24> counter;
        counter.Format(KCounterFormat, iCurrent + 1, count);
        const CFont* font = iFont.Font();
        const TRect bar(CounterRect());
        gc.UseFont(font);
        gc.SetBrushStyle(CGraphicsContext::ENullBrush);
        gc.SetPenStyle(CGraphicsContext::ESolidPen);
        gc.SetPenColor(KCounterColor());
        const TInt baseline = WunderlandDraw::CentredBaseline(*font, bar.Height());
        gc.DrawText(counter, bar, baseline, CGraphicsContext::ECenter);
        gc.DiscardFont();
        }
    }

// ---------------------------------------------------------------------------
// Touch: a swipe left shows the next screenshot, a swipe right the previous.

void CWunderlandScreenshotViewer::HandlePointerEventL(const TPointerEvent& aPointerEvent)
    {
    switch (aPointerEvent.iType)
        {
        case TPointerEvent::EButton1Down:
            iSwipeStartX = aPointerEvent.iPosition.iX;
            break;
        case TPointerEvent::EButton1Up:
            {
            const TInt dx = aPointerEvent.iPosition.iX - iSwipeStartX;
            if (dx <= -Px(KSwipe))
                {
                Move(1);
                }
            else if (dx >= Px(KSwipe))
                {
                Move(-1);
                }
            break;
            }
        default:
            break;
        }
    }
