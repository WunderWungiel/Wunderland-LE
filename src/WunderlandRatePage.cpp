#include <aknutils.h>
#include <avkon.hrh>
#include <gdi.h>
#include <w32std.h>
#include "WunderlandRatePage.h"

using WunderlandDraw::FillGradient;
using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    // The margins, box and button match the item page.
    const TInt KMargin = 10;           // around the box
    const TInt KBorder = 1;            // the box's outline (real pixels)
    const TInt KPad = 10;              // inside the box
    const TInt KStarSide = 40;         // at most; less when five don't fit
    const TInt KMinStarSide = 8;
    const TInt KStarGap = 10;
    const TInt KFramePad = 6;          // the stars to their focus frame
    const TInt KFrame = 2;             // the focus frame's width
    const TInt KButtonGap = 12;        // the stars' focus frame to the button
    const TInt KButtonHPad = 16;
    const TInt KButtonVPad = 8;
    const TInt KMinButtonWidth = 120;
    const TInt KFocusFrame = 2;        // around the focused button (real pixels)
    const TInt KBoldPercent = 90;      // of the primary font, as the item page's
    // A star's points in thousandths of its outer radius, from the centre of
    // the circle through its tips: the top tip first, clockwise, outer and
    // inner (0.382 of the outer) in turn
    const TInt KStarPoints = 10;
    const TInt KStarX[KStarPoints] = { 0, 225, 951, 363, 588, 0, -588, -363, -951, -225 };
    const TInt KStarY[KStarPoints] = { -1000, -309, -309, 118, 809, 382, 809, 118, -309, -309 };
    const TInt KStarWidth = 1902;      // in those units: tip to tip
    const TInt KStarHeight = 1809;     // the top tip to the bottom ones

    _LIT(KRate, "Rate");

    const TRgb KBoxColor()          { return KRgbWhite; }
    const TRgb KBorderColor()       { return TRgb(0xD4, 0xD4, 0xD4); }
    // The stars: gold when chosen, light grey otherwise, each with a darker outline
    const TRgb KStarOnColor()       { return TRgb(0xF7, 0xB5, 0x00); }
    const TRgb KStarOnEdgeColor()   { return TRgb(0xC8, 0x8A, 0x00); }
    const TRgb KStarOffColor()      { return TRgb(0xE2, 0xE2, 0xE2); }
    const TRgb KStarOffEdgeColor()  { return TRgb(0xB0, 0xB0, 0xB0); }
    // The item page's button and its frame for a focused screenshot
    const TRgb KButtonTopColor()      { return TRgb(0x4A, 0x97, 0xF0); }
    const TRgb KButtonBottomColor()   { return TRgb(0x10, 0x56, 0xB4); }
    const TRgb KButtonHiTopColor()    { return TRgb(0x1E, 0x6E, 0xD2); }
    const TRgb KButtonHiBottomColor() { return TRgb(0x08, 0x38, 0x7C); }
    const TRgb KButtonFrameColor()    { return KRgbWhite; }
    const TRgb KButtonTextColor()     { return KRgbWhite; }
    const TRgb KFocusColor()          { return TRgb(0x10, 0x56, 0xB4); }
    }

CWunderlandRatePage* CWunderlandRatePage::NewL(const CCoeControl& aParent)
    {
    CWunderlandRatePage* self = new (ELeave) CWunderlandRatePage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandRatePage::CWunderlandRatePage()
    {
    }

void CWunderlandRatePage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iTitle = KNullDesC().AllocL();
    UpdateFonts();
    }

CWunderlandRatePage::~CWunderlandRatePage()
    {
    delete iTitle;
    iBoldFont.Close();
    }

void CWunderlandRatePage::SetItemL(const TDesC& aTitle)
    {
    HBufC* title = aTitle.AllocL();
    delete iTitle;
    iTitle = title;
    iStars = 0;
    iChosen = EFalse;
    iRow = ERowStars;
    iDragStars = EFalse;
    iButtonDown = EFalse;
    DrawDeferred();
    }

TInt CWunderlandRatePage::Stars() const
    {
    return iStars;
    }

void CWunderlandRatePage::ShowMine(TInt aStars)
    {
    if (iChosen || aStars < 1 || aStars > KMaxStars)
        {
        return;
        }
    iStars = aStars;
    DrawDeferred();
    }

TBool CWunderlandRatePage::MoveStars(TInt aDelta)
    {
    const TInt target = iStars + aDelta;
    if (target < 1 || target > KMaxStars)
        {
        return EFalse;
        }
    Choose(target);
    return ETrue;
    }

void CWunderlandRatePage::SetStars(TInt aStars)
    {
    Choose(aStars);
    }

void CWunderlandRatePage::Choose(TInt aStars)
    {
    if (aStars < 1)
        {
        aStars = 1;
        }
    if (aStars > KMaxStars)
        {
        aStars = KMaxStars;
        }
    iChosen = ETrue;
    if (aStars != iStars)
        {
        iStars = aStars;
        DrawDeferred();
        }
    }

TInt CWunderlandRatePage::Highlighted() const
    {
    return iRow;
    }

void CWunderlandRatePage::SetHighlighted(TInt aRow)
    {
    if (aRow < 0 || aRow >= ERowCount)
        {
        return;
        }
    if (aRow != iRow)
        {
        iRow = aRow;
        DrawDeferred();
        }
    }

TBool CWunderlandRatePage::MoveHighlight(TInt aDelta)
    {
    const TInt target = iRow + aDelta;
    if (target < 0 || target >= ERowCount)
        {
        return EFalse;
        }
    SetHighlighted(target);
    return ETrue;
    }

// ---------------------------------------------------------------------------
// Layout

void CWunderlandRatePage::UpdateFonts()
    {
    iBoldFont.Update(EAknLogicalFontPrimaryFont, KBoldPercent, ETrue);   // errors keep the old one
    }

TRect CWunderlandRatePage::HeaderRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TSize(rect.Width(), WunderlandDraw::PageHeaderHeight()));
    }

// Everything at the top, under the header: on a landscape QVGA screen (E52)
// it still fits without scrolling.
void CWunderlandRatePage::Layout()
    {
    const TRect rect(Rect());
    const TInt left = rect.iTl.iX + Px(KMargin);
    const TInt right = rect.iBr.iX - Px(KMargin);
    const TInt top = HeaderRect().iBr.iY + Px(KMargin);
    const TInt inner = right - left - 2 * KBorder - 2 * Px(KPad) - 2 * (Px(KFramePad) + Px(KFrame));

    iStarGap = Px(KStarGap);
    iStarSide = (inner - (KMaxStars - 1) * iStarGap) / KMaxStars;
    if (iStarSide > Px(KStarSide))
        {
        iStarSide = Px(KStarSide);
        }
    if (iStarSide < KMinStarSide)
        {
        iStarSide = KMinStarSide;
        }
    const TInt rowW = KMaxStars * iStarSide + (KMaxStars - 1) * iStarGap;
    const TInt rowLeft = left + (right - left - rowW) / 2;
    const TInt rowTop = top + KBorder + Px(KPad) + Px(KFramePad) + Px(KFrame);
    iStarsRow = TRect(rowLeft, rowTop, rowLeft + rowW, rowTop + iStarSide);

    const CFont* bold = iBoldFont.Font();
    const TInt buttonTop = iStarsRow.iBr.iY + Px(KFramePad) + Px(KFrame) + Px(KButtonGap);
    TInt buttonW = bold->TextWidthInPixels(KRate) + 2 * Px(KButtonHPad);
    if (buttonW < Px(KMinButtonWidth))
        {
        buttonW = Px(KMinButtonWidth);
        }
    if (buttonW > right - left - 2 * KBorder - 2 * Px(KPad))
        {
        buttonW = right - left - 2 * KBorder - 2 * Px(KPad);
        }
    const TInt buttonLeft = left + (right - left - buttonW) / 2;
    iButton = TRect(buttonLeft, buttonTop, buttonLeft + buttonW,
                    buttonTop + bold->HeightInPixels() + 2 * Px(KButtonVPad));
    iBox = TRect(left, top, right, iButton.iBr.iY + Px(KPad) + KBorder);
    }

void CWunderlandRatePage::SizeChanged()
    {
    UpdateFonts();   // the layout fonts follow the screen layout
    Layout();
    }

TRect CWunderlandRatePage::StarRect(TInt aIndex) const
    {
    const TInt x = iStarsRow.iTl.iX + aIndex * (iStarSide + iStarGap);
    return TRect(TPoint(x, iStarsRow.iTl.iY), TSize(iStarSide, iStarSide));
    }

// Half a gap on each side of a star counts as that star; left of the row 1,
// right of it 5.
TInt CWunderlandRatePage::StarAt(TInt aX) const
    {
    const TInt x = aX - iStarsRow.iTl.iX + iStarGap / 2;
    if (x < 0)
        {
        return 1;
        }
    const TInt star = x / (iStarSide + iStarGap) + 1;
    return star > KMaxStars ? KMaxStars : star;
    }

// ---------------------------------------------------------------------------
// Input

void CWunderlandRatePage::HandlePointerEventL(const TPointerEvent& aPointerEvent)
    {
    // Only delivered on touch devices
    const TPoint pos(aPointerEvent.iPosition);
    TRect starsArea(iStarsRow);
    starsArea.Grow(Px(KFramePad) + Px(KFrame), Px(KFramePad) + Px(KFrame));
    switch (aPointerEvent.iType)
        {
        case TPointerEvent::EButton1Down:
            iDragStars = EFalse;
            iButtonDown = EFalse;
            if (starsArea.Contains(pos))
                {
                iDragStars = ETrue;
                SetHighlighted(ERowStars);
                Choose(StarAt(pos.iX));
                }
            else if (iButton.Contains(pos))
                {
                iButtonDown = ETrue;
                SetHighlighted(ERowButton);
                }
            break;
        case TPointerEvent::EDrag:
            if (iDragStars)
                {
                Choose(StarAt(pos.iX));   // follows the finger along the row
                }
            break;
        case TPointerEvent::EButton1Up:
            iDragStars = EFalse;
            if (iButtonDown && iButton.Contains(pos))
                {
                iButtonDown = EFalse;
                ReportEventL(MCoeControlObserver::EEventStateChanged);
                }
            iButtonDown = EFalse;
            break;
        default:
            break;
        }
    }

// ---------------------------------------------------------------------------
// Drawing

void CWunderlandRatePage::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    const TRect header(HeaderRect());
    WunderlandDraw::DrawPageHeader(gc, header, *iTitle);

    const TRect rect(Rect());
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(WunderlandDraw::PageColor());
    gc.DrawRect(TRect(rect.iTl.iX, header.iBr.iY, rect.iBr.iX, rect.iBr.iY));

    // The white box with its outline
    gc.SetPenStyle(CGraphicsContext::ESolidPen);
    gc.SetPenColor(KBorderColor());
    gc.SetBrushColor(KBoxColor());
    gc.DrawRect(iBox);

    for (TInt i = 0; i < KMaxStars; ++i)
        {
        DrawStar(gc, StarRect(i), i < iStars);
        }
    if (iRow == ERowStars)
        {
        // A blue frame around the row, as around the item page's framed screenshot
        gc.SetPenStyle(CGraphicsContext::ESolidPen);
        gc.SetPenColor(KFocusColor());
        gc.SetBrushStyle(CGraphicsContext::ENullBrush);
        TRect ring(iStarsRow);
        ring.Grow(Px(KFramePad), Px(KFramePad));
        for (TInt f = 0; f < Px(KFrame); ++f)
            {
            ring.Grow(1, 1);
            gc.DrawRect(ring);
            }
        }

    DrawButton(gc);
    }

// A filled star with a darker outline, as big as fits aRect, centred in it.
void CWunderlandRatePage::DrawStar(CWindowGc& aGc, const TRect& aRect, TBool aOn) const
    {
    const TInt side = aRect.Width() < aRect.Height() ? aRect.Width() : aRect.Height();
    const TInt radius = side * 1000 / KStarWidth;            // the outer radius, in pixels
    const TInt height = radius * KStarHeight / 1000;
    const TInt cx = aRect.iTl.iX + aRect.Width() / 2;
    const TInt cy = aRect.iTl.iY + (aRect.Height() - height) / 2 + radius;   // the circle's centre
    TPoint points[KStarPoints];
    for (TInt i = 0; i < KStarPoints; ++i)
        {
        points[i] = TPoint(cx + KStarX[i] * radius / 1000, cy + KStarY[i] * radius / 1000);
        }
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(aOn ? KStarOnEdgeColor() : KStarOffEdgeColor());
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(aOn ? KStarOnColor() : KStarOffColor());
    aGc.DrawPolygon(points, KStarPoints);
    }

// As the item page's button: blue, darker with a white frame when focused.
void CWunderlandRatePage::DrawButton(CWindowGc& aGc) const
    {
    if (iRow == ERowButton)
        {
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(KButtonFrameColor());
        aGc.DrawRect(iButton);
        TRect inner(iButton);
        inner.Shrink(KFocusFrame, KFocusFrame);
        FillGradient(aGc, inner, KButtonHiTopColor(), KButtonHiBottomColor());
        }
    else
        {
        FillGradient(aGc, iButton, KButtonTopColor(), KButtonBottomColor());
        }
    const CFont* font = iBoldFont.Font();
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KButtonTextColor());
    const TInt baseline = (iButton.Height() + font->AscentInPixels() - font->DescentInPixels()) / 2;
    aGc.DrawText(KRate, iButton, baseline, CGraphicsContext::ECenter);
    aGc.DiscardFont();
    }
