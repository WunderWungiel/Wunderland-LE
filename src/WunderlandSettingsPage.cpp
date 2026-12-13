#include <aknutils.h>
#include <gdi.h>
#include <w32std.h>
#include "WunderlandDrawUtils.h"
#include "WunderlandSettingsPage.h"

using WunderlandDraw::FillRoundGradient;
using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    const TInt KMargin = 10;           // page edges to the rows
    const TInt KGap = 14;              // above the first row, between rows
    const TInt KRowVPad = 14;          // above the name, below the value
    const TInt KLineGap = 4;           // between the name and the value
    const TInt KMinRowHeight = 60;     // rows double as touch targets
    const TInt KRowTextPad = 14;       // text inset inside the row
    const TInt KCornerRadius = 4;
    const TInt KMaxDrawnText = 64;

    _LIT(KTitle, "Settings");
    _LIT(KInstallTo, "Install to");
    _LIT(KPlatform, "Show apps for");

    // Rows: the same look as on the Categories page
    const TRgb KRowTopColor()        { return KRgbWhite; }
    const TRgb KRowBottomColor()     { return TRgb(0xF7, 0xF8, 0xF9); }
    const TRgb KRowBorderColor()     { return TRgb(0xC4, 0xC9, 0xCE); }
    const TRgb KLabelColor()         { return TRgb(0x3A, 0x3D, 0x40); }
    const TRgb KValueColor()         { return TRgb(0x80, 0x84, 0x8A); }
    const TRgb KHiTopColor()         { return WunderlandDraw::MenuHighlightTop(); }
    const TRgb KHiBottomColor()      { return WunderlandDraw::MenuHighlightBottom(); }
    const TRgb KHiBorderColor()      { return TRgb(0x33, 0x36, 0x3A); }
    const TRgb KHiLabelColor()       { return KRgbWhite; }
    const TRgb KHiValueColor()       { return TRgb(0xDD, 0xDF, 0xE2); }
    }

CWunderlandSettingsPage* CWunderlandSettingsPage::NewL(const CCoeControl& aParent)
    {
    CWunderlandSettingsPage* self = new (ELeave) CWunderlandSettingsPage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandSettingsPage::CWunderlandSettingsPage()
    : iHighlighted(-1), iPressed(-1)
    {
    }

void CWunderlandSettingsPage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    for (TInt i = 0; i < ERowCount; i++)
        {
        iValues[i] = KNullDesC().AllocL();
        }
    }

CWunderlandSettingsPage::~CWunderlandSettingsPage()
    {
    for (TInt i = 0; i < ERowCount; i++)
        {
        delete iValues[i];
        }
    }

void CWunderlandSettingsPage::SetValueL(TRow aRow, const TDesC& aValue)
    {
    if (aRow < 0 || aRow >= ERowCount)
        {
        return;
        }
    HBufC* value = aValue.AllocL();
    delete iValues[aRow];
    iValues[aRow] = value;
    DrawDeferred();
    }

TInt CWunderlandSettingsPage::Count() const
    {
    return ERowCount;
    }

TInt CWunderlandSettingsPage::Highlighted() const
    {
    return iHighlighted;
    }

void CWunderlandSettingsPage::SetHighlighted(TInt aIndex)
    {
    if (aIndex < -1 || aIndex >= Count())
        {
        aIndex = -1;
        }
    if (aIndex != iHighlighted)
        {
        iHighlighted = aIndex;
        DrawDeferred();
        }
    }

TBool CWunderlandSettingsPage::MoveHighlight(TInt aDelta)
    {
    const TInt target = iHighlighted + aDelta;
    if (iHighlighted < 0 || target < 0 || target >= Count())
        {
        return EFalse;
        }
    SetHighlighted(target);
    return ETrue;
    }

// ---------------------------------------------------------------------------
// Geometry. Every row fits on the smallest screen: no scrolling.

const CFont* CWunderlandSettingsPage::LabelFont() const
    {
    return AknLayoutUtils::FontFromId(EAknLogicalFontPrimarySmallFont);
    }

const CFont* CWunderlandSettingsPage::ValueFont() const
    {
    return AknLayoutUtils::FontFromId(EAknLogicalFontSecondaryFont);
    }

TRect CWunderlandSettingsPage::HeaderRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TSize(rect.Width(), WunderlandDraw::PageHeaderHeight()));
    }

TRect CWunderlandSettingsPage::RowRect(TInt aIndex) const
    {
    const TRect rect(Rect());
    TInt h = 2 * Px(KRowVPad) + LabelFont()->HeightInPixels() + Px(KLineGap)
        + ValueFont()->HeightInPixels();
    if (h < Px(KMinRowHeight))
        {
        h = Px(KMinRowHeight);
        }
    const TInt top = HeaderRect().iBr.iY + Px(KGap) + aIndex * (h + Px(KGap));
    return TRect(rect.iTl.iX + Px(KMargin), top, rect.iBr.iX - Px(KMargin), top + h);
    }

TInt CWunderlandSettingsPage::ItemAt(const TPoint& aPos) const
    {
    for (TInt i = 0; i < Count(); i++)
        {
        if (RowRect(i).Contains(aPos))
            {
            return i;
            }
        }
    return -1;
    }

// ---------------------------------------------------------------------------
// Input

// Only delivered on touch devices (S60 5th Edition). A tap (down and up on
// the same row) highlights the row and tells the observer.
void CWunderlandSettingsPage::HandlePointerEventL(const TPointerEvent& aPointerEvent)
    {
    const TPoint pos(aPointerEvent.iPosition);
    switch (aPointerEvent.iType)
        {
        case TPointerEvent::EButton1Down:
            iPressed = ItemAt(pos);
            break;
        case TPointerEvent::EButton1Up:
            {
            const TInt item = ItemAt(pos);
            const TBool tapped = (item >= 0 && item == iPressed);
            iPressed = -1;
            if (tapped)
                {
                SetHighlighted(item);
                ReportEventL(MCoeControlObserver::EEventStateChanged);
                }
            break;
            }
        default:
            break;
        }
    }

// ---------------------------------------------------------------------------
// Drawing

void CWunderlandSettingsPage::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    const TRect rect(Rect());
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(WunderlandDraw::PageColor());
    gc.DrawRect(TRect(rect.iTl.iX, HeaderRect().iBr.iY, rect.iBr.iX, rect.iBr.iY));
    for (TInt i = 0; i < Count(); i++)
        {
        DrawRow(gc, i);
        }
    WunderlandDraw::DrawPageHeader(gc, HeaderRect(), KTitle);
    }

void CWunderlandSettingsPage::DrawRow(CWindowGc& aGc, TInt aIndex) const
    {
    const TRect row(RowRect(aIndex));
    const TBool highlighted = (aIndex == iHighlighted);

    // 1px border: the outer shape in the border colour, the gradient inside it
    const TRgb border(highlighted ? KHiBorderColor() : KRowBorderColor());
    FillRoundGradient(aGc, row, border, border, KCornerRadius);
    TRect inner(row);
    inner.Shrink(1, 1);
    FillRoundGradient(aGc, inner,
                      highlighted ? KHiTopColor() : KRowTopColor(),
                      highlighted ? KHiBottomColor() : KRowBottomColor(),
                      KCornerRadius - 1);

    const TDesC* value = iValues[aIndex];
    const TDesC* label = (aIndex == ERowPlatform) ? &KPlatform() : &KInstallTo();

    const CFont* labelFont = LabelFont();
    const CFont* valueFont = ValueFont();
    const TInt textLeft = row.iTl.iX + Px(KRowTextPad);
    const TInt textWidth = row.iBr.iX - Px(KRowTextPad) - textLeft;
    if (textWidth <= 0)
        {
        return;
        }
    // The two lines centred in the row together
    const TInt block = labelFont->HeightInPixels() + Px(KLineGap) + valueFont->HeightInPixels();
    const TInt top = row.iTl.iY + (row.Height() - block) / 2;

    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);

    TBuf<KMaxDrawnText> text(label->Left(KMaxDrawnText));
    AknTextUtils::ClipToFit(text, *labelFont, textWidth);
    aGc.UseFont(labelFont);
    aGc.SetPenColor(highlighted ? KHiLabelColor() : KLabelColor());
    aGc.DrawText(text, TPoint(textLeft, top + labelFont->AscentInPixels()));
    aGc.DiscardFont();

    text.Copy(value->Left(KMaxDrawnText));
    AknTextUtils::ClipToFit(text, *valueFont, textWidth);
    aGc.UseFont(valueFont);
    aGc.SetPenColor(highlighted ? KHiValueColor() : KValueColor());
    aGc.DrawText(text, TPoint(textLeft,
        top + labelFont->HeightInPixels() + Px(KLineGap) + valueFont->AscentInPixels()));
    aGc.DiscardFont();
    }
