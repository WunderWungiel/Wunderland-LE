// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <aknutils.h>
#include <e32base.h>
#include <fbs.h>
#include <gdi.h>
#include <w32std.h>
#include "WunderlandAppList.h"
#include "WunderlandDrawUtils.h"
#include <wunderlandle_0xe4f76ead_stars.mbg>

using WunderlandDraw::FillGradient;
using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    const TInt KItemGranularity = 16;
    const TInt KMinRowHeight = 60;     // rows double as touch targets
    const TInt KMargin = 10;           // around the box; the scroll bar sits in the right one
    const TInt KTitleGap = 6;          // between the title and the box
    const TInt KBorder = 1;            // the box's outline
    const TInt KIconPad = 8;           // around the icon inside its row
    const TInt KRowVPad = 10;          // space above/below the text block
    const TInt KLineGap = 2;           // between the name and the subtitle
    const TInt KStarsGap = 3;          // between the subtitle and the stars
    const TInt KTextHPad = 10;         // left of the text (after the icon) and right of it
    const TInt KStarGap = 1;
    const TInt KSubtitlePercent = 78;  // of the secondary font's height
    const TInt KNamePercent = 90;      // of the primary font's height
    const TInt KMaxStars = 5;
    const TInt KScrollBarWidth = 4;
    const TInt KMinThumbHeight = 8;
    const TInt KDragThreshold = 8;     // pixels before a tap becomes a drag
    const TInt KMaxDrawnText = 40;     // matches TItem's buffers
    const TInt KBadgePercent = 50;     // the badge's diameter, of the icon's side
    const TInt KBadgeRing = 1;         // white ring around it (real pixels)
    // Ask for the next page when its loading row is this many rows (or
    // fewer) below the bottom of the screen, so it's usually there before
    // the user gets to it.
    const TInt KPrefetchRows = 3;

    using WunderlandDraw::KLoadingText;
    using WunderlandDraw::KLoadFailedText;
    _LIT(KEmptyText, "No items");

    const TRgb KBackgroundColor()   { return WunderlandDraw::PageColor(); }   // around the box
    const TRgb KBoxColor()          { return KRgbWhite; }
    const TRgb KBorderColor()       { return WunderlandDraw::BorderColor(); }
    const TRgb KSeparatorColor()    { return TRgb(0xE6, 0xE6, 0xE6); }   // between rows
    const TRgb KTitleColor()        { return TRgb(0x5A, 0x5A, 0x5A); }
    // Highlight: dark grey gradient
    const TRgb KHiTopColor()        { return WunderlandDraw::ListHighlightTop(); }
    const TRgb KHiBottomColor()     { return WunderlandDraw::ListHighlightBottom(); }
    const TRgb KNameColor()         { return KRgbBlack; }
    const TRgb KSubtitleColor()     { return TRgb(0x80, 0x80, 0x80); }
    const TRgb KHiNameColor()       { return KRgbWhite; }
    const TRgb KHiSubtitleColor()   { return TRgb(0xE0, 0xE0, 0xE0); }
    const TRgb KIconTextColor()     { return KRgbWhite; }
    const TRgb KBadgeColor()        { return TRgb(0x1E, 0x6E, 0xD2); }   // the buttons' blue
    const TRgb KBadgeRingColor()    { return KRgbWhite; }
    const TRgb KBadgeArrowColor()   { return KRgbWhite; }
    const TRgb KTrackColor()        { return TRgb(0xDC, 0xDC, 0xDC); }
    const TRgb KThumbColor()        { return TRgb(0x8A, 0x8A, 0x8A); }

    // Placeholder icon colours, picked from the app name
    TRgb IconColor(const TDesC& aName)
        {
        TUint hash = 0;
        for (TInt i = 0; i < aName.Length(); ++i)
            {
            hash = hash * 31 + aName[i];
            }
        switch (hash % 6)
            {
            case 0:  return TRgb(0x2E, 0x7D, 0xC8);   // blue
            case 1:  return TRgb(0x3C, 0xA0, 0x46);   // green
            case 2:  return TRgb(0xE0, 0x7A, 0x1E);   // orange
            case 3:  return TRgb(0x8E, 0x44, 0xB4);   // purple
            case 4:  return TRgb(0xC8, 0x32, 0x32);   // red
            default: return TRgb(0x1E, 0x9A, 0x9A);   // teal
            }
        }

    _LIT(KStarsFile, "\\resource\\apps\\WunderlandLE_0xE4F76EAD_stars.mbm");

    CFbsBitmap* LoadBitmapL(const TDesC& aFile, TInt aId)
        {
        CFbsBitmap* bitmap = new (ELeave) CFbsBitmap;
        CleanupStack::PushL(bitmap);
        User::LeaveIfError(bitmap->Load(aFile, aId));
        CleanupStack::Pop(bitmap);
        return bitmap;
        }
    }

CWunderlandAppList* CWunderlandAppList::NewL(const CCoeControl& aParent)
    {
    CWunderlandAppList* self = new (ELeave) CWunderlandAppList;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandAppList::CWunderlandAppList()
    : iItems(KItemGranularity), iHighlighted(-1), iLoadState(ELoadDone)
    {
    }

void CWunderlandAppList::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iLoadCallBack = new (ELeave) CAsyncCallBack(
        TCallBack(CWunderlandAppList::LoadMoreCallBack, this), CActive::EPriorityStandard);

    TFileName file(KStarsFile);
    User::LeaveIfError(CompleteWithAppPath(file));   // drive the app is installed on
    iStarOn      = LoadBitmapL(file, EMbmWunderlandle_0xe4f76ead_starsStar_p_s);
    iStarOnMask  = LoadBitmapL(file, EMbmWunderlandle_0xe4f76ead_starsStar_p_s_mask);
    iStarOff     = LoadBitmapL(file, EMbmWunderlandle_0xe4f76ead_starsStar_g_s);
    iStarOffMask = LoadBitmapL(file, EMbmWunderlandle_0xe4f76ead_starsStar_g_s_mask);
    UpdateFonts();
    }

void CWunderlandAppList::UpdateFonts()
    {
    // Errors leave the previous (or the plain layout) font in use.
    iNameFont.Update(EAknLogicalFontPrimaryFont, KNamePercent, ETrue);
    iSubtitleFont.Update(EAknLogicalFontSecondaryFont, KSubtitlePercent, EFalse);
    }

CWunderlandAppList::~CWunderlandAppList()
    {
    if (iLoadCallBack)
        {
        iLoadCallBack->Cancel();
        }
    delete iLoadCallBack;
    delete iStarOn;
    delete iStarOnMask;
    delete iStarOff;
    delete iStarOffMask;
    iNameFont.Close();
    iSubtitleFont.Close();
    iItems.Close();
    iIcons.ResetAndDestroy();
    iIconMasks.ResetAndDestroy();
    }

void CWunderlandAppList::Reset()
    {
    iItems.Reset();
    iIcons.ResetAndDestroy();
    iIconMasks.ResetAndDestroy();
    iHighlighted = -1;
    iScrollY = 0;
    iDragged = EFalse;
    iHeaderDrag = EFalse;
    iHeaderCanDrag = EFalse;
    iLoadState = ELoadDone;
    iLoadCallBack->Cancel();
    DrawDeferred();
    }

void CWunderlandAppList::AppendL(const TDesC& aName, const TDesC& aSubtitle, TInt aRating, TInt aId)
    {
    TItem item;
    item.iId = aId;
    item.iBadge = EFalse;
    item.iName = aName.Left(item.iName.MaxLength());
    item.iSubtitle = aSubtitle.Left(item.iSubtitle.MaxLength());
    item.iRating = aRating < 0 ? 0 : (aRating > KMaxStars ? KMaxStars : aRating);
    // Room in all three arrays first, so they stay the same length
    iIcons.ReserveL(iItems.Count() + 1);
    iIconMasks.ReserveL(iItems.Count() + 1);
    iItems.AppendL(item);
    iIcons.Append(NULL);       // can't fail after ReserveL
    iIconMasks.Append(NULL);
    DrawDeferred();
    }

void CWunderlandAppList::TruncateTo(TInt aCount)
    {
    for (TInt i = iItems.Count() - 1; i >= aCount && i >= 0; --i)
        {
        delete iIcons[i];
        iIcons.Remove(i);
        delete iIconMasks[i];
        iIconMasks.Remove(i);
        iItems.Remove(i);
        }
    if (iHighlighted >= iItems.Count())
        {
        iHighlighted = iItems.Count() - 1;
        }
    SetScroll(iScrollY);   // the content height changed
    DrawDeferred();
    }

void CWunderlandAppList::SetIcon(TInt aIndex, CFbsBitmap* aBitmap, CFbsBitmap* aMask)
    {
    if (aIndex < 0 || aIndex >= iIcons.Count() || !aBitmap)
        {
        delete aBitmap;
        delete aMask;
        return;
        }
    delete iIcons[aIndex];
    iIcons[aIndex] = aBitmap;
    delete iIconMasks[aIndex];
    iIconMasks[aIndex] = aMask;
    DrawDeferred();
    }

void CWunderlandAppList::SetBadge(TInt aIndex, TBool aBadge)
    {
    if (aIndex >= 0 && aIndex < iItems.Count() && iItems[aIndex].iBadge != aBadge)
        {
        iItems[aIndex].iBadge = aBadge;
        DrawDeferred();
        }
    }

TInt CWunderlandAppList::ItemId(TInt aIndex) const
    {
    return aIndex >= 0 && aIndex < iItems.Count() ? iItems[aIndex].iId : 0;
    }

const TDesC& CWunderlandAppList::ItemName(TInt aIndex) const
    {
    if (aIndex < 0 || aIndex >= iItems.Count())
        {
        return KNullDesC;
        }
    return iItems[aIndex].iName;
    }

TSize CWunderlandAppList::IconSize() const
    {
    const TInt size = RowHeight() - 2 * Px(KIconPad);
    return TSize(size, size);
    }

TSize CWunderlandAppList::IconSize(TInt /*aRow*/, const TSize& /*aImageSize*/) const
    {
    return IconSize();   // every row's icon is the same square
    }

void CWunderlandAppList::SetHeader(MWunderlandAppListHeader* aHeader)
    {
    iHeader = aHeader;
    HeaderChanged();
    }

void CWunderlandAppList::HeaderChanged()
    {
    SetScroll(iScrollY);   // the content height changed
    DrawDeferred();
    }

void CWunderlandAppList::ScrollToShow(TInt aTop, TInt aBottom)
    {
    if (aTop < iScrollY)
        {
        SetScroll(aTop);
        }
    else if (aBottom > iScrollY + Rect().Height())
        {
        const TInt scroll = aBottom - Rect().Height();
        SetScroll(scroll > aTop ? aTop : scroll);
        }
    }

void CWunderlandAppList::ScrollToTop()
    {
    SetScroll(0);
    }

TInt CWunderlandAppList::ScrollY() const
    {
    return iScrollY;
    }

TInt CWunderlandAppList::FirstVisible() const
    {
    const TInt first = (iScrollY - RowsTop()) / RowHeight();
    return first > 0 ? first : 0;
    }

void CWunderlandAppList::SetTitle(const TDesC& aTitle)
    {
    iTitle = aTitle.Left(iTitle.MaxLength());
    SetScroll(iScrollY);   // the content height changed
    DrawDeferred();
    }

TInt CWunderlandAppList::Count() const
    {
    return iItems.Count();
    }

// ---------------------------------------------------------------------------
// Paged loading

void CWunderlandAppList::SetLoader(MWunderlandAppListLoader* aLoader)
    {
    iLoader = aLoader;
    CheckLoadMore();
    }

void CWunderlandAppList::SetMoreAvailable(TBool aMore)
    {
    iLoadState = aMore ? ELoadPending : ELoadDone;
    if (!aMore)
        {
        iLoadCallBack->Cancel();
        SetScroll(iScrollY);   // the loading row is gone: re-clamp
        }
    DrawDeferred();
    CheckLoadMore();   // the new page may not fill the screen
    }

void CWunderlandAppList::SetLoadFailed()
    {
    iLoadState = ELoadFailed;
    iLoadCallBack->Cancel();
    DrawDeferred();
    }

TBool CWunderlandAppList::IsLoading() const
    {
    return iLoadState == ELoadRequested;
    }

TBool CWunderlandAppList::RetryLoad()
    {
    if (iLoadState != ELoadFailed)
        {
        return EFalse;
        }
    iLoadState = ELoadPending;
    DrawDeferred();
    CheckLoadMore();
    return ETrue;
    }

TBool CWunderlandAppList::NeedsMore() const
    {
    if (iLoadState != ELoadPending || !iLoader)
        {
        return EFalse;
        }
    // Pixels between the bottom of the screen and the top of the loading row
    const TInt below = RowsTop() + Count() * RowHeight() - (iScrollY + Rect().Height());
    if (below <= KPrefetchRows * RowHeight())
        {
        return ETrue;
        }
    return iHighlighted >= Count() - KPrefetchRows;
    }

void CWunderlandAppList::CheckLoadMore()
    {
    if (iLoadCallBack && NeedsMore() && !iLoadCallBack->IsActive())
        {
        iLoadCallBack->CallBack();
        }
    }

TInt CWunderlandAppList::LoadMoreCallBack(TAny* aSelf)
    {
    static_cast<CWunderlandAppList*>(aSelf)->DoLoadMore();
    return KErrNone;
    }

void CWunderlandAppList::DoLoadMore()
    {
    if (!NeedsMore())   // scrolled back up, reset, ... in the meantime
        {
        return;
        }
    iLoadState = ELoadRequested;
    TRAPD(err, iLoader->HandleLoadMoreL(*this));
    if (err != KErrNone && iLoadState == ELoadRequested)
        {
        SetLoadFailed();
        }
    }

TInt CWunderlandAppList::Highlighted() const
    {
    return iHighlighted;
    }

void CWunderlandAppList::SetHighlighted(TInt aIndex)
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

TBool CWunderlandAppList::MoveHighlight(TInt aDelta)
    {
    const TInt target = iHighlighted + aDelta;
    if (iHighlighted >= 0 && target == Count() && RetryLoad())
        {
        EnsureVisible(iHighlighted);   // brings the loading row into view
        return ETrue;
        }
    if (iHighlighted < 0 || target < 0 || target >= Count())
        {
        return EFalse;
        }
    SetHighlighted(target);
    return ETrue;
    }

// ---------------------------------------------------------------------------
// Geometry (control coordinates; rows are scrolled by iScrollY)

const CFont* CWunderlandAppList::NameFont() const
    {
    return iNameFont.Font();
    }

const CFont* CWunderlandAppList::SubtitleFont() const
    {
    return iSubtitleFont.Font();
    }

const CFont* CWunderlandAppList::TitleFont() const
    {
    return WunderlandDraw::HeadingFont();
    }

TInt CWunderlandAppList::RowHeight() const
    {
    // Room for all three lines whether or not this list shows subtitles,
    // so every list has the same row (and icon) size.
    const TInt textHeight = NameFont()->HeightInPixels() + KLineGap
                          + SubtitleFont()->HeightInPixels() + KStarsGap
                          + StarsHeight() + 2 * Px(KRowVPad);
    return textHeight > Px(KMinRowHeight) ? textHeight : Px(KMinRowHeight);
    }

TInt CWunderlandAppList::RowCount() const
    {
    return Count() + (iLoadState != ELoadDone ? 1 : 0);
    }

TInt CWunderlandAppList::BoxRows() const
    {
    const TInt rows = RowCount();
    return rows > 0 ? rows : 1;
    }

TInt CWunderlandAppList::HeaderHeight() const
    {
    return iHeader ? iHeader->HeaderHeight() : 0;
    }

TInt CWunderlandAppList::RowsTop() const
    {
    TInt top = HeaderHeight() + Px(KMargin) + KBorder;
    if (iTitle.Length() > 0)
        {
        top += TitleFont()->HeightInPixels() + Px(KTitleGap);
        }
    return top;
    }

TInt CWunderlandAppList::ContentHeight() const
    {
    return RowsTop() + BoxRows() * RowHeight() + KBorder + Px(KMargin);
    }

TRect CWunderlandAppList::RowRect(TInt aRow) const
    {
    const TRect rect(Rect());
    const TInt rowH = RowHeight();
    const TInt top = rect.iTl.iY - iScrollY + RowsTop() + aRow * rowH;
    return TRect(rect.iTl.iX + Px(KMargin) + KBorder, top, rect.iBr.iX - Px(KMargin) - KBorder, top + rowH);
    }

TBool CWunderlandAppList::HasScrollBar() const
    {
    return ContentHeight() > Rect().Height();
    }

TInt CWunderlandAppList::RowAt(const TPoint& aPos) const
    {
    if (!Rect().Contains(aPos))
        {
        return -1;
        }
    const TInt y = aPos.iY - Rect().iTl.iY + iScrollY - RowsTop();
    if (y < 0)
        {
        return -1;   // the title or the margin above the box
        }
    const TInt row = y / RowHeight();
    return row < RowCount() ? row : -1;
    }

TInt CWunderlandAppList::ItemAt(const TPoint& aPos) const
    {
    const TInt row = RowAt(aPos);
    return row < Count() ? row : -1;
    }

TBool CWunderlandAppList::IsLoadingRowAt(const TPoint& aPos) const
    {
    return iLoadState != ELoadDone && RowAt(aPos) == Count();
    }

void CWunderlandAppList::SetScroll(TInt aScrollY)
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
    CheckLoadMore();
    }

void CWunderlandAppList::EnsureVisible(TInt aIndex)
    {
    const TInt rowH = RowHeight();
    // The first row brings the title back (not the header above it); the
    // last one the margin under the box.
    const TInt top = aIndex == 0 ? HeaderHeight() : RowsTop() + aIndex * rowH;
    // On the last row, also show the loading row under it
    const TInt shown = aIndex + (aIndex == Count() - 1 && iLoadState != ELoadDone ? 2 : 1);
    const TInt bottom = shown >= RowCount() ? ContentHeight() : RowsTop() + shown * rowH;
    if (top < iScrollY)
        {
        SetScroll(top);
        }
    else if (bottom > iScrollY + Rect().Height())
        {
        TInt scroll = bottom - Rect().Height();
        if (scroll > top)
            {
            scroll = top;   // screen shorter than the rows: the row itself wins
            }
        SetScroll(scroll);
        }
    else
        {
        CheckLoadMore();   // SetScroll() does it on the other paths
        }
    }

void CWunderlandAppList::SizeChanged()
    {
    UpdateFonts();         // the layout fonts follow the screen layout
    SetScroll(iScrollY);   // re-clamp after rotation / layout change
    if (iHighlighted >= 0)
        {
        EnsureVisible(iHighlighted);
        }
    }

// ---------------------------------------------------------------------------
// Input

void CWunderlandAppList::HandlePointerEventL(const TPointerEvent& aPointerEvent)
    {
    // Only delivered on touch devices (S60 5th Edition). Dragging scrolls by
    // pixels; a tap without a drag highlights the row. A sideways drag that
    // starts where the header scrolls sideways goes to the header.
    const TPoint pos(aPointerEvent.iPosition);
    switch (aPointerEvent.iType)
        {
        case TPointerEvent::EButton1Down:
            {
            iDragStartX = pos.iX;
            iDragStartY = pos.iY;
            iDragStartScroll = iScrollY;
            iDragged = EFalse;
            iHeaderDrag = EFalse;
            iHeaderCanDrag = EFalse;
            const TPoint inContent(pos.iX - Rect().iTl.iX, pos.iY - Rect().iTl.iY + iScrollY);
            if (iHeader && Rect().Contains(pos) && inContent.iY < HeaderHeight())
                {
                iHeaderCanDrag = iHeader->HeaderDragStart(inContent);
                }
            break;
            }
        case TPointerEvent::EDrag:
            {
            const TInt dx = pos.iX - iDragStartX;
            const TInt dy = iDragStartY - pos.iY;
            if (!iDragged)
                {
                if (iHeaderCanDrag && Abs(dx) >= KDragThreshold && Abs(dx) > Abs(dy))
                    {
                    iDragged = ETrue;
                    iHeaderDrag = ETrue;
                    }
                else if (Abs(dy) >= KDragThreshold)
                    {
                    iDragged = ETrue;
                    }
                }
            if (iHeaderDrag)
                {
                iHeader->HandleHeaderDrag(dx);
                }
            else if (iDragged)
                {
                SetScroll(iDragStartScroll + dy);
                }
            break;
            }
        case TPointerEvent::EButton1Up:
            if (!iDragged)
                {
                const TInt item = ItemAt(pos);
                const TPoint inContent(pos.iX - Rect().iTl.iX, pos.iY - Rect().iTl.iY + iScrollY);
                if (iHeader && Rect().Contains(pos) && inContent.iY < HeaderHeight())
                    {
                    iDragged = EFalse;
                    iHeader->HandleHeaderTapL(inContent);
                    break;
                    }
                if (item >= 0)
                    {
                    SetHighlighted(item);
                    ReportEventL(MCoeControlObserver::EEventStateChanged);
                    }
                else if (IsLoadingRowAt(pos))
                    {
                    RetryLoad();   // no-op unless the page had failed
                    }
                }
            iDragged = EFalse;
            iHeaderDrag = EFalse;
            iHeaderCanDrag = EFalse;
            break;
        default:
            break;
        }
    }

// ---------------------------------------------------------------------------
// Drawing

void CWunderlandAppList::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    const TRect rect(Rect());
    gc.SetClippingRect(rect);

    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KBackgroundColor());
    gc.DrawRect(rect);

    TInt top = rect.iTl.iY - iScrollY;   // of the content
    if (iHeader)
        {
        const TInt headerH = HeaderHeight();
        const TRect header(rect.iTl.iX, top, rect.iBr.iX, top + headerH);
        if (header.iBr.iY > rect.iTl.iY)   // else scrolled off the top
            {
            iHeader->DrawHeader(gc, header);
            }
        top += headerH;   // the title and the box follow it
        }
    if (iTitle.Length() > 0)
        {
        const CFont* font = TitleFont();
        const TInt width = rect.Width() - 2 * Px(KMargin);
        if (width > 0)
            {
            TBuf<KMaxDrawnText> text(iTitle);
            AknTextUtils::ClipToFit(text, *font, width);
            gc.UseFont(font);
            gc.SetBrushStyle(CGraphicsContext::ENullBrush);
            gc.SetPenStyle(CGraphicsContext::ESolidPen);
            gc.SetPenColor(KTitleColor());
            gc.DrawText(text, TPoint(rect.iTl.iX + Px(KMargin), top + Px(KMargin) + font->AscentInPixels()));
            gc.DiscardFont();
            }
        }

    // The white box with its outline; the rows go inside
    const TInt rowH = RowHeight();
    const TInt boxRows = BoxRows();
    const TInt rowsTop = rect.iTl.iY - iScrollY + RowsTop();
    const TRect box(rect.iTl.iX + Px(KMargin), rowsTop - KBorder,
                    rect.iBr.iX - Px(KMargin), rowsTop + boxRows * rowH + KBorder);
    gc.SetPenStyle(CGraphicsContext::ESolidPen);
    gc.SetPenColor(KBorderColor());
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KBoxColor());
    gc.DrawRect(box);

    const TInt count = Count();
    TInt first = (iScrollY - RowsTop()) / rowH;
    if (first < 0)
        {
        first = 0;
        }
    for (TInt i = first; i < boxRows; ++i)
        {
        const TRect row(RowRect(i));
        if (row.iTl.iY >= rect.iBr.iY)
            {
            break;
            }
        if (i < count)
            {
            DrawRow(gc, i, row);
            }
        else
            {
            // The loading row, or "No items" in an empty list
            DrawRowBackground(gc, i, row, EFalse);
            const TDesC& text = iLoadState == ELoadDone ? KEmptyText()
                              : (iLoadState == ELoadFailed ? KLoadFailedText() : KLoadingText());
            WunderlandDraw::DrawStatusText(gc, TRect(row.iTl.iX + Px(KTextHPad), row.iTl.iY,
                                                     row.iBr.iX - Px(KTextHPad), row.iBr.iY), text);
            }
        }

    if (HasScrollBar())
        {
        DrawScrollBar(gc);
        }
    gc.CancelClippingRect();
    }

// The box is already white: only the highlight and the line under the row
// (not under the last one, the box outline is there) need drawing.
void CWunderlandAppList::DrawRowBackground(CWindowGc& aGc, TInt aRow, const TRect& aRect,
                                           TBool aHighlighted) const
    {
    if (aHighlighted)
        {
        FillGradient(aGc, aRect, KHiTopColor(), KHiBottomColor());
        return;
        }
    if (aRow < BoxRows() - 1)
        {
        aGc.SetPenStyle(CGraphicsContext::ESolidPen);
        aGc.SetPenColor(KSeparatorColor());
        const TInt y = aRect.iBr.iY - 1;
        aGc.DrawLine(TPoint(aRect.iTl.iX, y), TPoint(aRect.iBr.iX, y));   // end point excluded
        }
    }

void CWunderlandAppList::DrawRow(CWindowGc& aGc, TInt aIndex, const TRect& aRow) const
    {
    const TItem& item = iItems[aIndex];
    const TBool highlighted = (aIndex == iHighlighted);
    DrawRowBackground(aGc, aIndex, aRow, highlighted);

    // Square icon, inset from the row's edges
    const TInt iconSize = aRow.Height() - 2 * Px(KIconPad);
    const TRect iconRect(TPoint(aRow.iTl.iX + Px(KIconPad), aRow.iTl.iY + Px(KIconPad)),
                         TSize(iconSize, iconSize));
    DrawIcon(aGc, aIndex, iconRect);
    if (item.iBadge)
        {
        DrawBadge(aGc, iconRect);
        }

    // Name, subtitle and stars under each other, centred vertically as a block
    const TInt textLeft = iconRect.iBr.iX + Px(KTextHPad);
    const TInt textWidth = aRow.iBr.iX - Px(KTextHPad) - textLeft;
    if (textWidth <= 0)
        {
        return;
        }
    const CFont* nameFont = NameFont();
    const CFont* subFont = SubtitleFont();
    const TBool hasSubtitle = item.iSubtitle.Length() > 0;
    TInt blockH = nameFont->HeightInPixels() + KStarsGap + StarsHeight();
    if (hasSubtitle)
        {
        blockH += KLineGap + subFont->HeightInPixels();
        }
    TInt y = aRow.iTl.iY + (aRow.Height() - blockH) / 2;

    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);

    TBuf<KMaxDrawnText> text(item.iName);
    AknTextUtils::ClipToFit(text, *nameFont, textWidth);   // "..." when too long
    aGc.UseFont(nameFont);
    aGc.SetPenColor(highlighted ? KHiNameColor() : KNameColor());
    aGc.DrawText(text, TPoint(textLeft, y + nameFont->AscentInPixels()));
    aGc.DiscardFont();
    y += nameFont->HeightInPixels();

    if (hasSubtitle)
        {
        y += KLineGap;
        text = item.iSubtitle;
        AknTextUtils::ClipToFit(text, *subFont, textWidth);
        aGc.UseFont(subFont);
        aGc.SetPenColor(highlighted ? KHiSubtitleColor() : KSubtitleColor());
        aGc.DrawText(text, TPoint(textLeft, y + subFont->AscentInPixels()));
        aGc.DiscardFont();
        y += subFont->HeightInPixels();
        }

    if (StarsWidth() <= textWidth)
        {
        DrawStars(aGc, item.iRating, TPoint(textLeft, y + KStarsGap));
        }
    }

void CWunderlandAppList::DrawIcon(CWindowGc& aGc, TInt aIndex, const TRect& aRect) const
    {
    const CFbsBitmap* icon = iIcons[aIndex];
    if (icon)
        {
        const CFbsBitmap* mask = iIconMasks[aIndex];
        const TRect source(icon->SizeInPixels());
        if (source.Size() == aRect.Size())
            {
            if (mask)
                {
                aGc.BitBltMasked(aRect.iTl, icon, source, mask, EFalse);
                }
            else
                {
                aGc.BitBlt(aRect.iTl, icon, source);
                }
            }
        else if (mask)   // made before a layout switch: stretched until reloaded
            {
            aGc.DrawBitmapMasked(aRect, icon, source, mask, EFalse);
            }
        else
            {
            aGc.DrawBitmap(aRect, icon, source);
            }
        return;
        }

    // Placeholder until the icon arrives (or if it can't be loaded): a
    // square in a colour derived from the name, with its first letter.
    const TItem& aItem = iItems[aIndex];
    aGc.SetPenStyle(CGraphicsContext::ENullPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(IconColor(aItem.iName));
    aGc.DrawRect(aRect);

    if (aItem.iName.Length() == 0)
        {
        return;
        }
    const CFont* font = AknLayoutUtils::FontFromId(EAknLogicalFontTitleFont);
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KIconTextColor());
    const TInt baseline = WunderlandDraw::CentredBaseline(*font, aRect.Height());
    aGc.DrawText(aItem.iName.Left(1), aRect, baseline, CGraphicsContext::ECenter);
    aGc.DiscardFont();
    }

// A blue disc in a white ring, inside the icon's top right corner, with a
// white arrow pointing up: a triangle on a stem.
void CWunderlandAppList::DrawBadge(CWindowGc& aGc, const TRect& aIcon) const
    {
    const TInt d = aIcon.Width() * KBadgePercent / 100;
    if (d < 8)
        {
        return;   // too small to read
        }
    const TRect disc(TPoint(aIcon.iBr.iX - d, aIcon.iTl.iY), TSize(d, d));
    aGc.SetPenStyle(CGraphicsContext::ENullPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(KBadgeRingColor());
    aGc.DrawEllipse(disc);
    TRect inner(disc);
    inner.Shrink(KBadgeRing, KBadgeRing);
    aGc.SetBrushColor(KBadgeColor());
    aGc.DrawEllipse(inner);

    const TPoint c(disc.Center());
    const TInt r = d / 2;
    const TInt head = r * 55 / 100;    // the tip above the centre
    const TInt halfW = r / 2;          // half the triangle's width
    const TInt stemW = r / 5 > 1 ? r / 5 : 1;   // half the stem's width
    const TInt foot = r * 55 / 100;    // the stem's end below the centre
    const TPoint arrow[] =
        {
        TPoint(c.iX, c.iY - head),
        TPoint(c.iX + halfW, c.iY),
        TPoint(c.iX + stemW, c.iY),
        TPoint(c.iX + stemW, c.iY + foot),
        TPoint(c.iX - stemW, c.iY + foot),
        TPoint(c.iX - stemW, c.iY),
        TPoint(c.iX - halfW, c.iY)
        };
    aGc.SetBrushColor(KBadgeArrowColor());
    aGc.DrawPolygon(arrow, sizeof(arrow) / sizeof(arrow[0]), CGraphicsContext::EWinding);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    }

TInt CWunderlandAppList::StarsWidth() const
    {
    return KMaxStars * iStarOn->SizeInPixels().iWidth + (KMaxStars - 1) * KStarGap;
    }

TInt CWunderlandAppList::StarsHeight() const
    {
    return iStarOn->SizeInPixels().iHeight;
    }

// The small (9x8) stars at their native size, left to right from aTopLeft.
void CWunderlandAppList::DrawStars(CWindowGc& aGc, TInt aRating, const TPoint& aTopLeft) const
    {
    const TSize size(iStarOn->SizeInPixels());
    const TRect source(size);
    TPoint pos(aTopLeft);
    for (TInt s = 0; s < KMaxStars; ++s)
        {
        const TBool on = (s < aRating);
        aGc.BitBltMasked(pos, on ? iStarOn : iStarOff, source, on ? iStarOnMask : iStarOffMask, EFalse);
        pos.iX += size.iWidth + KStarGap;
        }
    }

// In the right margin, next to the box
void CWunderlandAppList::DrawScrollBar(CWindowGc& aGc) const
    {
    const TRect rect(Rect());
    const TRect track(rect.iBr.iX - 1 - KScrollBarWidth, rect.iTl.iY, rect.iBr.iX - 1, rect.iBr.iY);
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
