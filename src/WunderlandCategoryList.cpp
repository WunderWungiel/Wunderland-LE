// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <aknutils.h>
#include <badesca.h>
#include <gdi.h>
#include <w32std.h>
#include "WunderlandCategoryList.h"
#include "WunderlandDrawUtils.h"

using WunderlandDraw::AccentColor;
using WunderlandDraw::DrawMenuRow;
using WunderlandDraw::HiAccentColor;
using WunderlandDraw::KChevron;
using WunderlandDraw::MenuRowTextColor;
using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    const TInt KItemGranularity = 8;
    const TInt KHeadingGranularity = 2;
    const TInt KMargin = 10;           // page edges to the rows and the heading
    const TInt KHeadingVPad = 8;       // above/below the heading text
    const TInt KHeadingLineGap = 2;    // between the heading's lines when it wraps
    const TInt KTitleLineGranularity = 2;
    const TInt KRowGap = 8;            // between rows
    const TInt KRowVPad = 22;          // above/below the row text: thick rows
    const TInt KMinRowHeight = 60;     // rows double as touch targets
    const TInt KRowTextPad = 14;       // name and "»" inset inside the row
    const TInt KCornerRadius = 4;
    const TInt KScrollBarWidth = 4;    // drawn inside the right margin
    const TInt KMinThumbHeight = 8;
    const TInt KDragThreshold = 8;     // pixels before a tap becomes a drag
    const TInt KMaxDrawnText = 64;
    const TInt KDetailGap = 10;        // between the name and its detail
    const TInt KDotSize = 10;          // the chosen row's dot
    const TInt KUpdateBadgeSize = 20;
    const TInt KUpdateBadgeInset = 6;

    _LIT(KHeading, "Categories");

    const TRgb KBackgroundColor()    { return WunderlandDraw::PageColor(); }
    const TRgb KHeadingColor()       { return TRgb(0x6A, 0x6E, 0x73); }
    // The rows: WunderlandDraw::DrawMenuRow, with these for the detail
    const TRgb KDetailColor()        { return TRgb(0x80, 0x84, 0x8A); }
    const TRgb KHiDetailColor()      { return TRgb(0xDD, 0xDF, 0xE2); }
    const TRgb KTrackColor()         { return TRgb(0xE8, 0xE8, 0xE8); }
    const TRgb KThumbColor()         { return TRgb(0x8A, 0x8A, 0x8A); }

    void DrawUpdateBadge(CWindowGc& aGc, const TRect& aBadge, const TRgb& aColor)
        {
        const TInt left = aBadge.iTl.iX;
        const TInt top = aBadge.iTl.iY;
        const TInt right = aBadge.iBr.iX;
        const TInt bottom = aBadge.iBr.iY;
        const TInt stroke = Px(2);
        const TInt corner = Px(1);
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(aColor);
        aGc.DrawRect(TRect(left + corner, top, right - corner, top + stroke));
        aGc.DrawRect(TRect(left + corner, bottom - stroke, right - corner, bottom));
        aGc.DrawRect(TRect(left, top + corner, left + stroke, bottom - corner));
        aGc.DrawRect(TRect(right - stroke, top + corner, right, bottom - corner));

        // The diagonal arrow points into the frame from its upper-right corner.
        const TPoint arrow[] =
            {
            TPoint(left + Px(12), top + stroke),
            TPoint(right - stroke, top + stroke),
            TPoint(right - stroke, top + Px(8)),
            TPoint(left + Px(12), top + Px(13)),
            TPoint(left + Px(15), top + Px(15)),
            TPoint(left + Px(5), top + Px(15)),
            TPoint(left + Px(5), top + Px(5)),
            TPoint(left + Px(8), top + Px(8))
            };
        aGc.DrawPolygon(arrow, sizeof(arrow) / sizeof(arrow[0]));
        aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
        aGc.SetPenStyle(CGraphicsContext::ESolidPen);
        }
    }

CWunderlandCategoryList* CWunderlandCategoryList::NewL(const CCoeControl& aParent)
    {
    CWunderlandCategoryList* self = new (ELeave) CWunderlandCategoryList;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandCategoryList::CWunderlandCategoryList()
    : iChosen(-1), iHighlighted(-1)
    {
    }

void CWunderlandCategoryList::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iItems = new (ELeave) CDesC16ArrayFlat(KItemGranularity);
    iDetails = new (ELeave) CDesC16ArrayFlat(KItemGranularity);
    iHeadings = new (ELeave) CDesC16ArrayFlat(KHeadingGranularity);
    iTitle = KHeading().AllocL();
    iTitleWrap = KHeading().AllocL();
    iTitleLines = new (ELeave) CArrayFixFlat<TPtrC>(KTitleLineGranularity);
    }

CWunderlandCategoryList::~CWunderlandCategoryList()
    {
    delete iStatus;
    delete iTitleLines;
    delete iTitleWrap;
    delete iTitle;
    iHeadingRows.Close();
    iFlags.Close();
    delete iHeadings;
    delete iDetails;
    delete iItems;
    }

void CWunderlandCategoryList::Reset()
    {
    iItems->Reset();
    iDetails->Reset();
    iFlags.Reset();
    iHeadings->Reset();
    iHeadingRows.Reset();
    iChosen = -1;
    iHighlighted = -1;
    iScrollY = 0;
    iDragged = EFalse;
    DrawDeferred();
    }

void CWunderlandCategoryList::AppendL(const TDesC& aName)
    {
    AppendL(aName, KNullDesC);
    }

void CWunderlandCategoryList::AppendL(const TDesC& aName, const TDesC& aDetail)
    {
    AppendL(aName, aDetail, 0);
    }

// All three arrays or none
void CWunderlandCategoryList::AppendL(const TDesC& aName, const TDesC& aDetail, TUint aFlags)
    {
    User::LeaveIfError(iFlags.Append(aFlags));
    TRAPD(err, iItems->AppendL(aName));
    if (err == KErrNone)
        {
        TRAP(err, iDetails->AppendL(aDetail));
        if (err != KErrNone)
            {
            iItems->Delete(iItems->Count() - 1);
            }
        }
    if (err != KErrNone)
        {
        iFlags.Remove(iFlags.Count() - 1);
        User::Leave(err);
        }
    DrawDeferred();
    }

// Both arrays or neither
void CWunderlandCategoryList::AppendHeadingL(const TDesC& aTitle)
    {
    iHeadings->AppendL(aTitle);
    const TInt err = iHeadingRows.Append(Count());
    if (err != KErrNone)
        {
        iHeadings->Delete(iHeadings->Count() - 1);
        User::Leave(err);
        }
    SetScroll(iScrollY);   // the content got taller
    DrawDeferred();
    }

void CWunderlandCategoryList::SetChoiceMode(TBool aChoice)
    {
    iChoice = aChoice;
    DrawDeferred();
    }

void CWunderlandCategoryList::SetChosen(TInt aIndex)
    {
    iChosen = aIndex;
    DrawDeferred();
    }

const CFont* CWunderlandCategoryList::DetailFont() const
    {
    return AknLayoutUtils::FontFromId(EAknLogicalFontSecondaryFont);
    }

void CWunderlandCategoryList::SetTitleL(const TDesC& aTitle)
    {
    HBufC* title = aTitle.AllocLC();
    HBufC* wrap = aTitle.AllocL();
    CleanupStack::Pop(title);
    iTitleLines->Reset();   // they point into the old iTitleWrap
    delete iTitleWrap;
    iTitleWrap = wrap;
    delete iTitle;
    iTitle = title;
    WrapTitleL();
    SetScroll(iScrollY);   // the heading's height may have changed
    DrawDeferred();
    }

// The heading wraps to the rows' width, so a long one ("Lists show the apps
// made for") fits on a narrow screen. WrapToArrayL() writes into the text it
// wraps (a _LIT panics KERN-EXEC 3): it gets iTitleWrap, refreshed from
// iTitle each time, which lives as long as the lines pointing into it.
void CWunderlandCategoryList::WrapTitleL()
    {
    iTitleLines->Reset();
    const TInt width = Rect().Width() - 2 * Px(KMargin);
    if (width <= 0)
        {
        return;   // no size yet: drawn on one line until SizeChanged()
        }
    TPtr text(iTitleWrap->Des());
    text.Copy(*iTitle);
    AknTextUtils::WrapToArrayL(text, width, *HeadingFont(), *iTitleLines);
    }

void CWunderlandCategoryList::SetHeader(MWunderlandListHeader* aHeader)
    {
    iHeader = aHeader;
    SetScroll(iScrollY);
    DrawDeferred();
    }

void CWunderlandCategoryList::ScrollToTop()
    {
    SetScroll(0);
    }

void CWunderlandCategoryList::SetStatusL(const TDesC& aText, TBool aRetry)
    {
    HBufC* status = aText.Length() > 0 ? aText.AllocL() : NULL;
    delete iStatus;
    iStatus = status;
    iRetry = status && aRetry;
    SetScroll(iScrollY);   // the content got shorter or longer
    DrawDeferred();
    }

TBool CWunderlandCategoryList::CanRetry() const
    {
    return iRetry;
    }

void CWunderlandCategoryList::SetRetryObserver(MWunderlandRetryObserver* aObserver)
    {
    iRetryObserver = aObserver;
    }

TInt CWunderlandCategoryList::Count() const
    {
    return iItems->MdcaCount();
    }

TInt CWunderlandCategoryList::Highlighted() const
    {
    return iHighlighted;
    }

void CWunderlandCategoryList::SetHighlighted(TInt aIndex)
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
    if (aIndex >= 0)
        {
        EnsureVisible(aIndex);
        }
    }

TBool CWunderlandCategoryList::MoveHighlight(TInt aDelta)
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
// Geometry

const CFont* CWunderlandCategoryList::HeadingFont() const
    {
    return WunderlandDraw::HeadingFont();
    }

const CFont* CWunderlandCategoryList::RowFont() const
    {
    return AknLayoutUtils::FontFromId(EAknLogicalFontPrimarySmallFont);
    }

TInt CWunderlandCategoryList::HeaderHeight() const
    {
    return iHeader ? iHeader->ListHeaderHeight() : 0;
    }

TInt CWunderlandCategoryList::HeadingHeight() const
    {
    const TInt lines = iTitleLines->Count() > 0 ? iTitleLines->Count() : 1;
    return Px(KHeadingVPad) + lines * HeadingFont()->HeightInPixels()
        + (lines - 1) * Px(KHeadingLineGap) + Px(KHeadingVPad);
    }

TInt CWunderlandCategoryList::SectionHeadingHeight() const
    {
    return 2 * Px(KHeadingVPad) + HeadingFont()->HeightInPixels();
    }

TInt CWunderlandCategoryList::HeadingsBefore(TInt aIndex) const
    {
    TInt n = 0;
    const TInt count = iHeadingRows.Count();
    for (TInt i = 0; i < count; ++i)
        {
        if (iHeadingRows[i] <= aIndex)
            {
            ++n;
            }
        }
    return n;
    }

TBool CWunderlandCategoryList::StartsSection(TInt aIndex) const
    {
    return iHeadingRows.Find(aIndex) != KErrNotFound;
    }

TInt CWunderlandCategoryList::RowHeight() const
    {
    const TInt h = RowFont()->HeightInPixels() + 2 * Px(KRowVPad);
    return h > Px(KMinRowHeight) ? h : Px(KMinRowHeight);
    }

TInt CWunderlandCategoryList::RowTop(TInt aIndex) const
    {
    return HeaderHeight() + HeadingHeight() + aIndex * (RowHeight() + Px(KRowGap))
        + HeadingsBefore(aIndex) * SectionHeadingHeight();
    }

// The status line, if any, takes the place of one more row.
TInt CWunderlandCategoryList::ContentHeight() const
    {
    const TInt rows = Count() + (iStatus ? 1 : 0);
    return RowTop(rows) - Px(KRowGap) + Px(KMargin);   // bottom margin after the last row
    }

TBool CWunderlandCategoryList::HasScrollBar() const
    {
    return ContentHeight() > Rect().Height();
    }

TInt CWunderlandCategoryList::ItemAt(const TPoint& aPos) const
    {
    const TRect rect(Rect());
    if (!rect.Contains(aPos) || aPos.iX < rect.iTl.iX + Px(KMargin) || aPos.iX >= rect.iBr.iX - Px(KMargin))
        {
        return -1;
        }
    // Rows aren't evenly spaced with section headings between them; there
    // are only a few, so each is tried
    const TInt y = aPos.iY - rect.iTl.iY + iScrollY;
    const TInt rowH = RowHeight();
    const TInt count = Count();
    for (TInt i = 0; i < count; ++i)
        {
        const TInt top = RowTop(i);
        if (y < top)
            {
            return -1;   // in a gap or a heading above this row
            }
        if (y < top + rowH)
            {
            return i;
            }
        }
    return -1;
    }

TBool CWunderlandCategoryList::IsStatusAt(const TPoint& aPos) const
    {
    if (!iStatus || !Rect().Contains(aPos))
        {
        return EFalse;
        }
    const TInt y = aPos.iY - Rect().iTl.iY + iScrollY;
    return y >= RowTop(Count()) && y < RowTop(Count()) + RowHeight();
    }

void CWunderlandCategoryList::SetScroll(TInt aScrollY)
    {
    TInt maxScroll = ContentHeight() - Rect().Height();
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

void CWunderlandCategoryList::EnsureVisible(TInt aIndex)
    {
    // The first row brings the heading along, and the header too when the
    // whole of it fits with the row (it can be taller than the view), the
    // first of a section its heading, the last row its bottom margin
    const TInt bottom = aIndex == Count() - 1 ? ContentHeight() : RowTop(aIndex) + RowHeight() + Px(KRowGap);
    TInt top = RowTop(aIndex) - Px(KRowGap);
    if (aIndex == 0)
        {
        top = RowTop(0) + RowHeight() <= Rect().Height() ? 0 : HeaderHeight();
        }
    else if (StartsSection(aIndex))
        {
        top = RowTop(aIndex) - SectionHeadingHeight();
        }
    if (top < iScrollY)
        {
        SetScroll(top);
        }
    else if (bottom > iScrollY + Rect().Height())
        {
        SetScroll(bottom - Rect().Height());
        }
    }

void CWunderlandCategoryList::SizeChanged()
    {
    TRAPD(err, WrapTitleL());
    if (err != KErrNone)
        {
        iTitleLines->Reset();   // one line, cut by the screen edge
        }
    SetScroll(iScrollY);   // re-clamp after rotation / layout change
    if (iHighlighted >= 0)
        {
        EnsureVisible(iHighlighted);
        }
    }

// ---------------------------------------------------------------------------
// Input

void CWunderlandCategoryList::HandlePointerEventL(const TPointerEvent& aPointerEvent)
    {
    // Only delivered on touch devices (S60 5th Edition). Dragging scrolls by
    // pixels; a tap without a drag highlights the row.
    const TPoint pos(aPointerEvent.iPosition);
    switch (aPointerEvent.iType)
        {
        case TPointerEvent::EButton1Down:
            iDragStartY = pos.iY;
            iDragStartScroll = iScrollY;
            iDragged = EFalse;
            break;
        case TPointerEvent::EDrag:
            {
            const TInt dy = iDragStartY - pos.iY;
            if (!iDragged && Abs(dy) >= KDragThreshold)
                {
                iDragged = ETrue;
                }
            if (iDragged)
                {
                SetScroll(iDragStartScroll + dy);
                }
            break;
            }
        case TPointerEvent::EButton1Up:
            if (!iDragged)
                {
                const TInt item = ItemAt(pos);
                if (item >= 0)
                    {
                    SetHighlighted(item);
                    ReportEventL(MCoeControlObserver::EEventStateChanged);
                    }
                else if (iRetry && iRetryObserver && IsStatusAt(pos))
                    {
                    iRetryObserver->HandleRetryL(*this);
                    }
                else if (iHeader)
                    {
                    const TRect rect(Rect());
                    const TInt top = rect.iTl.iY - iScrollY;
                    const TRect header(rect.iTl.iX, top, rect.iBr.iX, top + HeaderHeight());
                    if (header.Contains(pos))
                        {
                        iHeader->HandleListHeaderTapL(pos, header);
                        }
                    }
                }
            iDragged = EFalse;
            break;
        default:
            break;
        }
    }

// ---------------------------------------------------------------------------
// Drawing

void CWunderlandCategoryList::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    const TRect rect(Rect());
    gc.SetClippingRect(rect);

    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KBackgroundColor());
    gc.DrawRect(rect);

    const TInt left = rect.iTl.iX + Px(KMargin);
    const TInt right = rect.iBr.iX - Px(KMargin);
    const TInt pageTop = rect.iTl.iY - iScrollY;

    if (iHeader)
        {
        const TInt headerH = HeaderHeight();
        if (pageTop + headerH > rect.iTl.iY)
            {
            iHeader->DrawListHeader(gc, TRect(rect.iTl.iX, pageTop, rect.iBr.iX, pageTop + headerH));
            gc.SetClippingRect(rect);   // in case the header changed it
            }
        }

    // Heading, left-aligned with the rows
    const CFont* headingFont = HeadingFont();
    gc.UseFont(headingFont);
    gc.SetBrushStyle(CGraphicsContext::ENullBrush);
    gc.SetPenStyle(CGraphicsContext::ESolidPen);
    gc.SetPenColor(KHeadingColor());
    const TInt headingTop = pageTop + HeaderHeight() + Px(KHeadingVPad);
    if (iTitleLines->Count() == 0)
        {
        gc.DrawText(*iTitle, TPoint(left, headingTop + headingFont->AscentInPixels()));
        }
    const TInt lineH = headingFont->HeightInPixels() + Px(KHeadingLineGap);
    for (TInt i = 0; i < iTitleLines->Count(); ++i)
        {
        gc.DrawText(iTitleLines->At(i), TPoint(left, headingTop + i * lineH + headingFont->AscentInPixels()));
        }
    // The section headings, each right above its first row
    const TInt sections = iHeadingRows.Count();
    for (TInt i = 0; i < sections; ++i)
        {
        const TInt top = pageTop + RowTop(iHeadingRows[i]) - SectionHeadingHeight() + Px(KHeadingVPad);
        if (top >= rect.iBr.iY || top + headingFont->HeightInPixels() <= rect.iTl.iY)
            {
            continue;
            }
        TBuf<KMaxDrawnText> text(iHeadings->MdcaPoint(i).Left(KMaxDrawnText));
        AknTextUtils::ClipToFit(text, *headingFont, right - left);
        gc.DrawText(text, TPoint(left, top + headingFont->AscentInPixels()));
        }
    gc.DiscardFont();

    const TInt rowH = RowHeight();
    const TInt count = Count();
    for (TInt i = 0; i < count; ++i)
        {
        const TInt top = pageTop + RowTop(i);
        if (top >= rect.iBr.iY)
            {
            break;
            }
        if (top + rowH > rect.iTl.iY)
            {
            DrawRow(gc, i, TRect(left, top, right, top + rowH));
            }
        }
    if (iStatus)
        {
        const TInt top = pageTop + RowTop(count);
        WunderlandDraw::DrawStatusText(gc, TRect(left, top, right, top + rowH), *iStatus);
        }

    if (HasScrollBar())
        {
        DrawScrollBar(gc);
        }
    gc.CancelClippingRect();
    }

void CWunderlandCategoryList::DrawRow(CWindowGc& aGc, TInt aIndex, const TRect& aRow) const
    {
    const TBool highlighted = (aIndex == iHighlighted);

    DrawMenuRow(aGc, aRow, highlighted, KCornerRadius);

    const CFont* font = RowFont();
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(MenuRowTextColor(highlighted));
    const TInt baseline = aRow.iTl.iY
        + WunderlandDraw::CentredBaseline(*font, aRow.Height());

    const TUint flags = aIndex < iFlags.Count() ? iFlags[aIndex] : 0;
    // On the right: an update badge, "»", or in a choice list the chosen row's dot (the
    // space is kept on the other rows, so the details line up)
    TInt rightX;
    if (iChoice)
        {
        const TInt dot = Px(KDotSize);
        rightX = aRow.iBr.iX - Px(KRowTextPad) - dot;
        if (aIndex == iChosen)
            {
            const TInt dotTop = aRow.iTl.iY + (aRow.Height() - dot) / 2;
            aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
            aGc.SetBrushColor(MenuRowTextColor(highlighted));
            aGc.SetPenColor(MenuRowTextColor(highlighted));
            aGc.DrawEllipse(TRect(TPoint(rightX, dotTop), TSize(dot, dot)));
            aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
            }
        }
    else if (flags & ERowUpdateBadge)
        {
        const TInt size = Px(KUpdateBadgeSize);
        const TInt inset = Px(KUpdateBadgeInset);
        rightX = aRow.iBr.iX - inset - size;
        const TRect badge(TPoint(rightX, aRow.iTl.iY + inset), TSize(size, size));
        DrawUpdateBadge(aGc, badge, highlighted ? HiAccentColor() : AccentColor());
        }
    else if (flags & ERowNoChevron)
        {
        rightX = aRow.iBr.iX - Px(KRowTextPad) + Px(KDetailGap);   // the detail ends at the padding
        }
    else
        {
        const TInt chevronW = font->TextWidthInPixels(KChevron);
        rightX = aRow.iBr.iX - Px(KRowTextPad) - chevronW;
        aGc.SetPenColor(highlighted ? HiAccentColor() : AccentColor());
        aGc.DrawText(KChevron, TPoint(rightX, baseline));
        aGc.SetPenColor(MenuRowTextColor(highlighted));
        }

    // The detail left of that, whole; the name gets the space that's left
    const TPtrC detail(aIndex < iDetails->Count() ? iDetails->MdcaPoint(aIndex) : KNullDesC());
    if (detail.Length() > 0)
        {
        const CFont* detailFont = DetailFont();
        const TInt detailW = detailFont->TextWidthInPixels(detail);
        rightX -= Px(KDetailGap) + detailW;   // the detail's left edge
        aGc.DiscardFont();
        aGc.UseFont(detailFont);
        const TBool accent = flags & ERowAccentDetail;
        if (accent)
            {
            aGc.SetPenColor(highlighted ? HiAccentColor() : AccentColor());
            }
        else
            {
            aGc.SetPenColor(highlighted ? KHiDetailColor() : KDetailColor());
            }
        aGc.DrawText(detail, TPoint(rightX, baseline));
        aGc.DiscardFont();
        aGc.UseFont(font);
        aGc.SetPenColor(MenuRowTextColor(highlighted));
        }

    const TInt textLeft = aRow.iTl.iX + Px(KRowTextPad);
    const TInt textWidth = rightX - Px(KRowTextPad) - textLeft;
    if (textWidth > 0)
        {
        TBuf<KMaxDrawnText> text(iItems->MdcaPoint(aIndex).Left(KMaxDrawnText));
        AknTextUtils::ClipToFit(text, *font, textWidth);   // "..." when too long
        aGc.DrawText(text, TPoint(textLeft, baseline));
        }
    aGc.DiscardFont();
    }

void CWunderlandCategoryList::DrawScrollBar(CWindowGc& aGc) const
    {
    const TRect rect(Rect());
    const TRect track(rect.iBr.iX - KScrollBarWidth, rect.iTl.iY, rect.iBr.iX, rect.iBr.iY);
    const TInt content = ContentHeight();
    const TInt view = rect.Height();
    TInt thumbH = track.Height() * view / content;
    if (thumbH < KMinThumbHeight)
        {
        thumbH = KMinThumbHeight;
        }
    const TInt maxScroll = content - view;
    const TInt thumbY = track.iTl.iY + (track.Height() - thumbH) * iScrollY / (maxScroll > 0 ? maxScroll : 1);
    aGc.SetPenStyle(CGraphicsContext::ENullPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(KTrackColor());
    aGc.DrawRect(track);
    aGc.SetBrushColor(KThumbColor());
    aGc.DrawRect(TRect(track.iTl.iX + 1, thumbY, track.iBr.iX - 1, thumbY + thumbH));
    }
