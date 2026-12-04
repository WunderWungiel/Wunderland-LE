#include <aknutils.h>
#include <gdi.h>
#include <w32std.h>
#include "WunderlandAccountPage.h"

using WunderlandDraw::FillGradient;
using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    const TInt KPanelHPad = 10;     // text and button to the panel's left/right edge
    const TInt KPanelVPad = 10;     // above the title, below the button
    const TInt KTitleGap = 4;       // between the title and the subtitle
    const TInt KButtonGap = 10;     // between the subtitle and the button
    const TInt KButtonVPad = 8;     // the button's text to its top/bottom edge
    const TInt KLineGap = 1;        // between wrapped lines (real pixels)
    const TInt KFocusFrame = 2;     // around the focused button (real pixels)
    const TInt KMaxTitleLines = 2;
    const TInt KMaxSubtitleLines = 3;
    const TInt KTitlePercent = 100;     // of the primary font, bold
    const TInt KSubtitlePercent = 85;   // of the secondary font
    const TInt KButtonPercent = 90;     // of the primary font, bold (as the item page's button)
    const TInt KMaxDrawnText = 40;      // of the button text

    _LIT(KTitle, "You are not signed into Wunderland");
    _LIT(KSubtitle, "Sign in or create an account to unlock more features!");
    _LIT(KButtonText, "Sign in or register");

    const TRgb KPageColor()           { return KRgbWhite; }
    const TRgb KPanelTopColor()       { return TRgb(0x5C, 0x5C, 0x5C); }
    const TRgb KPanelBottomColor()    { return TRgb(0x44, 0x44, 0x44); }
    const TRgb KTitleColor()          { return KRgbWhite; }
    const TRgb KSubtitleColor()       { return TRgb(0xDC, 0xDC, 0xDC); }
    // The item page's button: blue; darker with a white frame when focused
    const TRgb KButtonTopColor()      { return TRgb(0x4A, 0x97, 0xF0); }
    const TRgb KButtonBottomColor()   { return TRgb(0x10, 0x56, 0xB4); }
    const TRgb KButtonHiTopColor()    { return TRgb(0x1E, 0x6E, 0xD2); }
    const TRgb KButtonHiBottomColor() { return TRgb(0x08, 0x38, 0x7C); }
    const TRgb KButtonFrameColor()    { return KRgbWhite; }
    const TRgb KButtonTextColor()     { return KRgbWhite; }
    }

CWunderlandAccountPage* CWunderlandAccountPage::NewL(const CCoeControl& aParent)
    {
    CWunderlandAccountPage* self = new (ELeave) CWunderlandAccountPage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandAccountPage::CWunderlandAccountPage()
    : iHighlighted(EFalse)
    {
    }

void CWunderlandAccountPage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iTitle = KTitle().AllocL();
    iTitleLines = new (ELeave) CArrayFixFlat<TPtrC>(KMaxTitleLines);
    iSubtitle = KSubtitle().AllocL();
    iSubtitleLines = new (ELeave) CArrayFixFlat<TPtrC>(KMaxSubtitleLines);
    UpdateFonts();
    }

CWunderlandAccountPage::~CWunderlandAccountPage()
    {
    delete iSubtitleLines;
    delete iSubtitle;
    delete iTitleLines;
    delete iTitle;
    iTitleFont.Close();
    iSubtitleFont.Close();
    iButtonFont.Close();
    }

TInt CWunderlandAccountPage::Count() const
    {
    return 1;   // the button
    }

TInt CWunderlandAccountPage::Highlighted() const
    {
    return iHighlighted ? 0 : -1;
    }

void CWunderlandAccountPage::SetHighlighted(TInt aIndex)
    {
    const TBool highlighted = (aIndex == 0);
    if (highlighted != iHighlighted)
        {
        iHighlighted = highlighted;
        DrawDeferred();
        }
    }

TBool CWunderlandAccountPage::MoveHighlight(TInt /*aDelta*/)
    {
    return EFalse;   // one row: Up goes to the tab bar, Down stays
    }

void CWunderlandAccountPage::HandlePointerEventL(const TPointerEvent& aPointerEvent)
    {
    // Only delivered on touch devices (S60 5th Edition).
    if (aPointerEvent.iType == TPointerEvent::EButton1Up && ButtonRect().Contains(aPointerEvent.iPosition))
        {
        SetHighlighted(0);
        ReportEventL(MCoeControlObserver::EEventStateChanged);   // takes the focus from the tab bar
        }
    }

// The fonts follow the layout, which always comes with a SetRect().
// If wrapping fails, the texts are simply not shown.
void CWunderlandAccountPage::SizeChanged()
    {
    UpdateFonts();
    TRAPD(err, WrapTextL());
    if (err != KErrNone)
        {
        iTitleLines->Reset();
        iSubtitleLines->Reset();
        }
    }

void CWunderlandAccountPage::UpdateFonts()
    {
    iTitleFont.Update(EAknLogicalFontPrimaryFont, KTitlePercent, ETrue);
    iSubtitleFont.Update(EAknLogicalFontSecondaryFont, KSubtitlePercent, EFalse);
    iButtonFont.Update(EAknLogicalFontPrimaryFont, KButtonPercent, ETrue);
    }

TInt CWunderlandAccountPage::TextWidth() const
    {
    return Rect().Width() - 2 * Px(KPanelHPad);
    }

void CWunderlandAccountPage::WrapTextL()
    {
    WrapL(*iTitle, KTitle, *iTitleFont.Font(), *iTitleLines);
    if (iTitleLines->Count() > KMaxTitleLines)
        {
        iTitleLines->Delete(KMaxTitleLines, iTitleLines->Count() - KMaxTitleLines);
        }
    WrapL(*iSubtitle, KSubtitle, *iSubtitleFont.Font(), *iSubtitleLines);
    if (iSubtitleLines->Count() > KMaxSubtitleLines)
        {
        iSubtitleLines->Delete(KMaxSubtitleLines, iSubtitleLines->Count() - KMaxSubtitleLines);
        }
    }

// WrapToArrayL() writes into the text it wraps (a _LIT panics KERN-EXEC 3),
// so it gets aBuf, a heap copy of aText refreshed each time. The lines
// point into aBuf.
void CWunderlandAccountPage::WrapL(HBufC& aBuf, const TDesC& aText, const CFont& aFont,
                                   CArrayFixFlat<TPtrC>& aLines)
    {
    aLines.Reset();
    const TInt width = TextWidth();
    if (width <= 0)
        {
        return;
        }
    TPtr text(aBuf.Des());
    text.Copy(aText);
    AknTextUtils::WrapToArrayL(text, width, aFont, aLines);
    }

TInt CWunderlandAccountPage::TitleLineHeight() const
    {
    return iTitleFont.Font()->HeightInPixels() + KLineGap;
    }

TInt CWunderlandAccountPage::SubtitleLineHeight() const
    {
    return iSubtitleFont.Font()->HeightInPixels() + KLineGap;
    }

TRect CWunderlandAccountPage::ButtonRect() const
    {
    const TRect rect(Rect());
    TInt top = rect.iTl.iY + Px(KPanelVPad) + iTitleLines->Count() * TitleLineHeight() + Px(KTitleGap);
    top += iSubtitleLines->Count() * SubtitleLineHeight() + Px(KButtonGap);
    const TInt h = iButtonFont.Font()->HeightInPixels() + 2 * Px(KButtonVPad);
    return TRect(rect.iTl.iX + Px(KPanelHPad), top, rect.iBr.iX - Px(KPanelHPad), top + h);
    }

TRect CWunderlandAccountPage::PanelRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TPoint(rect.iBr.iX, ButtonRect().iBr.iY + Px(KPanelVPad)));
    }

void CWunderlandAccountPage::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    const TRect rect(Rect());
    gc.SetClippingRect(rect);
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KPageColor());
    gc.DrawRect(rect);

    const TRect panel(PanelRect());
    FillGradient(gc, panel, KPanelTopColor(), KPanelBottomColor());

    TInt top = rect.iTl.iY + Px(KPanelVPad);
    DrawLines(gc, *iTitleLines, *iTitleFont.Font(), KTitleColor(), TitleLineHeight(), top);
    top += Px(KTitleGap);
    DrawLines(gc, *iSubtitleLines, *iSubtitleFont.Font(), KSubtitleColor(), SubtitleLineHeight(), top);

    DrawButton(gc);
    gc.CancelClippingRect();
    }

// aLines from aTop down, left-aligned in the panel; aTop ends below the last.
void CWunderlandAccountPage::DrawLines(CWindowGc& aGc, const CArrayFixFlat<TPtrC>& aLines,
                                       const CFont& aFont, const TRgb& aColor, TInt aLineHeight,
                                       TInt& aTop) const
    {
    const TInt left = Rect().iTl.iX + Px(KPanelHPad);
    aGc.UseFont(&aFont);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(aColor);
    const TInt count = aLines.Count();
    for (TInt i = 0; i < count; ++i)
        {
        aGc.DrawText(aLines[i], TPoint(left, aTop + aFont.AscentInPixels()));
        aTop += aLineHeight;
        }
    aGc.DiscardFont();
    }

void CWunderlandAccountPage::DrawButton(CWindowGc& aGc) const
    {
    const TRect button(ButtonRect());
    if (iHighlighted)
        {
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(KButtonFrameColor());
        aGc.DrawRect(button);
        TRect inner(button);
        inner.Shrink(KFocusFrame, KFocusFrame);
        FillGradient(aGc, inner, KButtonHiTopColor(), KButtonHiBottomColor());
        }
    else
        {
        FillGradient(aGc, button, KButtonTopColor(), KButtonBottomColor());
        }
    const CFont* font = iButtonFont.Font();
    TBuf<KMaxDrawnText> text(KButtonText);
    AknTextUtils::ClipToFit(text, *font, button.Width() - 2 * Px(KPanelHPad));
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KButtonTextColor());
    const TInt baseline = (button.Height() + font->AscentInPixels() - font->DescentInPixels()) / 2;
    aGc.DrawText(text, button, baseline, CGraphicsContext::ECenter);
    aGc.DiscardFont();
    }
