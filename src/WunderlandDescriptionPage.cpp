// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <aknutils.h>
#include <gdi.h>
#include <w32std.h>
#include "WunderlandDescriptionPage.h"

using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    // The margins, title gap and box match the item page and its list.
    const TInt KMargin = 10;           // around the box; the scroll bar sits in the right one
    const TInt KTitleGap = 6;          // between "Description" and the box
    const TInt KBorder = 1;            // the box's outline
    const TInt KPad = 10;              // inside the box
    const TInt KLineGap = 2;           // between text lines (real pixels)
    const TInt KScrollLines = 3;       // per Up/Down
    const TInt KScrollBarWidth = 4;    // real pixels, as the list's
    const TInt KMinThumbHeight = 8;
    const TInt KTextPercent = 90;      // of the secondary font, as the item page's description
    const TInt KLineGranularity = 16;
    const TInt KMaxText = 8000;        // characters kept

    _LIT(KDescriptionTitle, "Description");

    const TRgb KBoxColor()          { return KRgbWhite; }
    const TRgb KBorderColor()       { return WunderlandDraw::BorderColor(); }
    const TRgb KTitleColor()        { return TRgb(0x5A, 0x5A, 0x5A); }   // the list's title
    const TRgb KTextColor()         { return TRgb(0x50, 0x50, 0x50); }   // the item page's description
    const TRgb KTrackColor()        { return TRgb(0xDC, 0xDC, 0xDC); }
    const TRgb KThumbColor()        { return TRgb(0x8A, 0x8A, 0x8A); }
    }

CWunderlandDescriptionPage* CWunderlandDescriptionPage::NewL(const CCoeControl& aParent)
    {
    CWunderlandDescriptionPage* self = new (ELeave) CWunderlandDescriptionPage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandDescriptionPage::CWunderlandDescriptionPage()
    {
    }

void CWunderlandDescriptionPage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iTitle = KNullDesC().AllocL();
    iLines = new (ELeave) CArrayFixFlat<TPtrC>(KLineGranularity);
    iTextFont.Update(EAknLogicalFontSecondaryFont, KTextPercent, EFalse);
    }

CWunderlandDescriptionPage::~CWunderlandDescriptionPage()
    {
    delete iLines;
    delete iWrap;
    delete iText;
    delete iTitle;
    iTextFont.Close();
    }

// Line breaks kept (\r\n, \r and the paragraph separator made \n), at most
// one empty line in a row; other white space runs made single spaces.
void CWunderlandDescriptionPage::SetTextL(const TDesC& aTitle, const TDesC& aDescription)
    {
    HBufC* title = aTitle.AllocLC();
    HBufC* text = HBufC::NewLC(aDescription.Length() < KMaxText ? aDescription.Length() : KMaxText);
    TPtr ptr(text->Des());
    TBool space = ETrue;   // drops white space at the start of a line
    TInt breaks = 0;       // line breaks since the last text
    const TInt length = aDescription.Length();
    for (TInt i = 0; i < length && ptr.Length() < ptr.MaxLength(); ++i)
        {
        const TChar c(aDescription[i]);
        if (c == '\r' && i + 1 < length && aDescription[i + 1] == '\n')
            {
            continue;   // the \n follows
            }
        if (c == '\n' || c == '\r' || c == 0x2029)
            {
            if (ptr.Length() > 0 && ptr[ptr.Length() - 1] == ' ')
                {
                ptr.SetLength(ptr.Length() - 1);   // no space at the end of a line
                }
            if (ptr.Length() > 0 && breaks < 2)
                {
                ptr.Append('\n');
                }
            ++breaks;
            space = ETrue;
            }
        else if (c == ' ' || c == '\t')
            {
            if (!space)
                {
                ptr.Append(' ');
                space = ETrue;
                }
            }
        else
            {
            ptr.Append(c);
            space = EFalse;
            breaks = 0;
            }
        }
    ptr.TrimRight();   // spaces and line breaks
    CleanupStack::Pop(2, title);

    delete iTitle;
    iTitle = title;
    delete iText;
    iText = text;
    TRAPD(err, WrapL());
    if (err != KErrNone)
        {
        iLines->Reset();   // an empty box rather than no page
        }
    iScrollY = 0;
    DrawDeferred();
    }

// Each line of iText wrapped on its own; an empty one stays an empty line.
void CWunderlandDescriptionPage::WrapL()
    {
    iLines->Reset();
    const TInt width = TextWidth();
    if (!iText || iText->Length() == 0 || width <= 0)
        {
        return;
        }
    // The wrap writes into its text, so it gets a fresh heap copy each time;
    // the lines point into it.
    if (!iWrap || iWrap->Des().MaxLength() < iText->Length())
        {
        HBufC* wrap = HBufC::NewL(iText->Length());
        delete iWrap;
        iWrap = wrap;
        }
    TPtr wrap(iWrap->Des());
    wrap.Copy(*iText);

    CArrayFixFlat<TPtrC>* lines = new (ELeave) CArrayFixFlat<TPtrC>(KLineGranularity);
    CleanupStack::PushL(lines);
    const CFont* font = iTextFont.Font();
    TInt start = 0;
    while (start <= wrap.Length())
        {
        TPtrC rest(wrap.Mid(start));
        TInt end = rest.Locate('\n');
        if (end == KErrNotFound)
            {
            end = rest.Length();
            }
        const TPtrC line(rest.Left(end));
        if (line.Length() == 0)
            {
            iLines->AppendL(TPtrC());
            }
        else
            {
            lines->Reset();
            AknTextUtils::WrapToArrayL(line, width, *font, *lines);
            for (TInt i = 0; i < lines->Count(); ++i)
                {
                iLines->AppendL((*lines)[i]);
                }
            }
        start += end + 1;   // past the \n
        }
    CleanupStack::PopAndDestroy(lines);
    }

TBool CWunderlandDescriptionPage::Scroll(TInt aDirection)
    {
    const TInt old = iScrollY;
    SetScroll(iScrollY + aDirection * KScrollLines * LineHeight());
    return iScrollY != old;
    }

// ---------------------------------------------------------------------------
// Layout

TRect CWunderlandDescriptionPage::HeaderRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TSize(rect.Width(), WunderlandDraw::PageHeaderHeight()));
    }

TRect CWunderlandDescriptionPage::ContentRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl.iX, HeaderRect().iBr.iY, rect.iBr.iX, rect.iBr.iY);
    }

TInt CWunderlandDescriptionPage::LineHeight() const
    {
    return iTextFont.Font()->HeightInPixels() + KLineGap;
    }

TInt CWunderlandDescriptionPage::BoxTop() const
    {
    return Px(KMargin) + WunderlandDraw::HeadingFont()->HeightInPixels() + Px(KTitleGap);
    }

TInt CWunderlandDescriptionPage::ContentHeight() const
    {
    const TInt lines = iLines->Count();
    const TInt textH = lines > 0 ? lines * LineHeight() - KLineGap : 0;
    return BoxTop() + 2 * KBorder + 2 * Px(KPad) + textH + Px(KMargin);
    }

TInt CWunderlandDescriptionPage::TextWidth() const
    {
    return Rect().Width() - 2 * Px(KMargin) - 2 * KBorder - 2 * Px(KPad);
    }

void CWunderlandDescriptionPage::SetScroll(TInt aScrollY)
    {
    TInt maxScroll = ContentHeight() - ContentRect().Height();
    if (maxScroll < 0)
        {
        maxScroll = 0;
        }
    if (aScrollY > maxScroll)
        {
        aScrollY = maxScroll;
        }
    if (aScrollY < 0)
        {
        aScrollY = 0;
        }
    if (aScrollY != iScrollY)
        {
        iScrollY = aScrollY;
        DrawDeferred();
        }
    }

void CWunderlandDescriptionPage::SizeChanged()
    {
    if (!iLines)
        {
        return;
        }
    iTextFont.Update(EAknLogicalFontSecondaryFont, KTextPercent, EFalse);   // follows the layout
    TRAPD(err, WrapL());   // for the new width
    if (err != KErrNone)
        {
        iLines->Reset();
        }
    SetScroll(iScrollY);   // re-clamped
    }

// ---------------------------------------------------------------------------
// Input

void CWunderlandDescriptionPage::HandlePointerEventL(const TPointerEvent& aPointerEvent)
    {
    // Only delivered on touch devices: dragging scrolls by pixels.
    switch (aPointerEvent.iType)
        {
        case TPointerEvent::EButton1Down:
            iDragStartY = aPointerEvent.iPosition.iY;
            iDragStartScroll = iScrollY;
            break;
        case TPointerEvent::EDrag:
            SetScroll(iDragStartScroll + iDragStartY - aPointerEvent.iPosition.iY);
            break;
        default:
            break;
        }
    }

// ---------------------------------------------------------------------------
// Drawing

void CWunderlandDescriptionPage::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    WunderlandDraw::DrawPageHeader(gc, HeaderRect(), *iTitle);

    const TRect content(ContentRect());
    gc.SetClippingRect(content);
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(WunderlandDraw::PageColor());
    gc.DrawRect(content);

    const TInt top = content.iTl.iY - iScrollY;   // of the content
    const TInt left = content.iTl.iX + Px(KMargin);
    const TInt right = content.iBr.iX - Px(KMargin);

    // "Description", as the list's title
    const CFont* heading = WunderlandDraw::HeadingFont();
    if (right > left)
        {
        gc.UseFont(heading);
        gc.SetBrushStyle(CGraphicsContext::ENullBrush);
        gc.SetPenStyle(CGraphicsContext::ESolidPen);
        gc.SetPenColor(KTitleColor());
        gc.DrawText(KDescriptionTitle, TPoint(left, top + Px(KMargin) + heading->AscentInPixels()));
        gc.DiscardFont();
        }

    // The white box with its outline, the text inside
    const TRect box(left, top + BoxTop(), right, top + ContentHeight() - Px(KMargin));
    gc.SetPenStyle(CGraphicsContext::ESolidPen);
    gc.SetPenColor(KBorderColor());
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KBoxColor());
    gc.DrawRect(box);

    const CFont* font = iTextFont.Font();
    const TInt lineH = LineHeight();
    const TInt textLeft = box.iTl.iX + KBorder + Px(KPad);
    TInt y = box.iTl.iY + KBorder + Px(KPad);
    gc.UseFont(font);
    gc.SetBrushStyle(CGraphicsContext::ENullBrush);
    gc.SetPenStyle(CGraphicsContext::ESolidPen);
    gc.SetPenColor(KTextColor());
    const TInt count = iLines->Count();
    for (TInt i = 0; i < count && y < content.iBr.iY; ++i, y += lineH)
        {
        if (y + lineH > content.iTl.iY && (*iLines)[i].Length() > 0)
            {
            gc.DrawText((*iLines)[i], TPoint(textLeft, y + font->AscentInPixels()));
            }
        }
    gc.DiscardFont();

    // The scroll bar, as the list's
    const TInt contentH = ContentHeight();
    const TInt view = content.Height();
    if (contentH > view && view > 0)
        {
        const TRect track(content.iBr.iX - 1 - KScrollBarWidth, content.iTl.iY,
                          content.iBr.iX - 1, content.iBr.iY);
        TInt thumbH = track.Height() * view / contentH;
        if (thumbH < KMinThumbHeight)
            {
            thumbH = KMinThumbHeight;
            }
        const TInt maxScroll = contentH - view;
        const TInt thumbY = track.iTl.iY + (track.Height() - thumbH) * iScrollY / maxScroll;
        gc.SetPenStyle(CGraphicsContext::ENullPen);
        gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        gc.SetBrushColor(KTrackColor());
        gc.DrawRect(track);
        gc.SetBrushColor(KThumbColor());
        gc.DrawRect(TRect(track.iTl.iX + 1, thumbY, track.iBr.iX - 1, thumbY + thumbH));
        }
    gc.CancelClippingRect();
    }
