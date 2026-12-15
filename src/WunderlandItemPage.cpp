// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <aknutils.h>
#include <fbs.h>
#include <gdi.h>
#include <uikon.hrh>   // KEllipsis
#include <w32std.h>
#include "WunderlandApiTypes.h"
#include "WunderlandAppList.h"
#include "WunderlandDrawUtils.h"
#include "WunderlandItemPage.h"

using WunderlandDraw::AccentColor;
using WunderlandDraw::DrawImage;
using WunderlandDraw::FillGradient;
using WunderlandDraw::HiAccentColor;
using WunderlandDraw::FitSize;
using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    const TInt KMargin = 10;           // around the info and the box (as in the list)
    const TInt KBorder = 1;            // the box's outline
    const TInt KPad = 10;              // inside the box's sections
    const TInt KInfoGap = 10;          // between the icon and its text
    const TInt KMinIconSide = 64;
    const TInt KLoadingHeight = 60;    // the box while the details load
    const TInt KButtonHPad = 16;       // "Download" to the button's left/right edge
    const TInt KButtonVPad = 8;
    const TInt KStackGap = 8;          // between the install state and the button under it
    const TInt KBarHeight = 14;        // the download's bar, under the state and button
    const TInt KStripeTick = 80000;    // microseconds between moves of the installing stripes
    const TInt KStripeStep = 2;        // pixels per move
    const TInt KMoreGap = 6;           // between the description and ">>"
    const TInt KStarsGap = 8;          // between "Reviews" and the stars
    const TInt KShotHeight = 120;      // screenshot thumbnails
    const TInt KShotGap = 8;
    const TInt KMinShotSlot = 100;     // narrower slots: fewer screenshots in the row
    const TInt KMinShotSlots = 3;
    const TInt KLineGap = 2;           // between text lines (real pixels)
    const TInt KFocusFrame = 2;        // around the focused button (real pixels)
    const TInt KShotFrame = 3;         // around the framed screenshot
    const TInt KDescLines = 5;         // of the description shown here
    const TInt KMaxDescription = 600;  // characters kept: more than five lines can show
    const TInt KBoldPercent = 90;      // of the primary font, as the list's names
    const TInt KTextPercent = 90;      // of the secondary font
    const TInt KInfoBoldPercent = 85;  // of the secondary font: publisher, category
    const TInt KInfoPercent = 78;      // of the secondary font: size, version (as the list's subtitles)
    const TInt KMaxDrawnText = 80;

    using WunderlandDraw::KLoadingText;
    using WunderlandDraw::KLoadFailedText;
    _LIT(KNotInstalled, "Not installed");
    _LIT(KInstalled, "Installed");
    _LIT(KUpdateAvailable, "Update available");
    _LIT(KDifferentVersion, "Different version available");
    _LIT(KDownload, "Download");
    _LIT(KOpen, "Open");
    _LIT(KUpdate, "Update");
    _LIT(KStartingDownload, "Starting download");
    _LIT(KDownloading, "Downloading");
    _LIT(KInstalling, "Installing");
    _LIT(KCancel, "Cancel");
    _LIT(KMore, ">>");
    using WunderlandDraw::KReviewsCount;
    _LIT(KRelatedTitle, "Related items");
    _LIT(KByFormat, "By %S");
    _LIT(KCategoryFormat, "%S > %S");
    _LIT(KVersionFormat, "v%S");
    _LIT(KBytesFormat, "%d B");
    _LIT(KKiloFormat, "%d KB");
    _LIT(KMegaFormat, "%d.%d MB");

    const TRgb KBoxColor()          { return KRgbWhite; }
    const TRgb KBorderColor()       { return WunderlandDraw::BorderColor(); }
    const TRgb KSeparatorColor()    { return TRgb(0xE6, 0xE6, 0xE6); }
    const TRgb KTextColor()         { return KRgbBlack; }
    const TRgb KGreyColor()         { return TRgb(0x80, 0x80, 0x80); }
    const TRgb KDescColor()         { return TRgb(0x50, 0x50, 0x50); }
    const TRgb KPlaceholderColor()  { return TRgb(0xDC, 0xDC, 0xDC); }
    // Highlighted description: the list's highlight
    const TRgb KHiTopColor()        { return WunderlandDraw::ListHighlightTop(); }
    const TRgb KHiBottomColor()     { return WunderlandDraw::ListHighlightBottom(); }
    const TRgb KHiTextColor()       { return KRgbWhite; }
    // The install box's button: blue, like the search bar's Go; darker with a white frame when focused
    const TRgb KButtonTopColor()      { return TRgb(0x4A, 0x97, 0xF0); }
    const TRgb KButtonBottomColor()   { return TRgb(0x10, 0x56, 0xB4); }
    const TRgb KButtonHiTopColor()    { return TRgb(0x1E, 0x6E, 0xD2); }
    const TRgb KButtonHiBottomColor() { return TRgb(0x08, 0x38, 0x7C); }
    const TRgb KButtonFrameColor()    { return KRgbWhite; }
    const TRgb KButtonTextColor()     { return KRgbWhite; }
    // The framed screenshot: the button's blue
    const TRgb KShotFrameColor()      { return TRgb(0x10, 0x56, 0xB4); }

    // The download's bar: an empty track, filled with the buttons' blue
    const TRgb KBarTrackColor()       { return TRgb(0xE6, 0xE6, 0xE6); }
    // The installing stripes: light ones over the blue
    const TRgb KStripeColor()         { return TRgb(0x7A, 0xB4, 0xF5); }

    TBool IsSpace(TChar aChar)
        {
        return aChar == ' ' || aChar == '\t' || aChar == '\r' || aChar == '\n';
        }

    void DrawTextLine(CWindowGc& aGc, const CFont& aFont, const TDesC& aText, const TRgb& aColor,
                      const TPoint& aTopLeft, TInt aWidth)
        {
        if (aWidth <= 0 || aText.Length() == 0)
            {
            return;
            }
        TBuf<KMaxDrawnText> text(aText.Left(KMaxDrawnText));
        AknTextUtils::ClipToFit(text, aFont, aWidth);   // "..." when too long
        aGc.UseFont(&aFont);
        aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
        aGc.SetPenStyle(CGraphicsContext::ESolidPen);
        aGc.SetPenColor(aColor);
        aGc.DrawText(text, TPoint(aTopLeft.iX, aTopLeft.iY + aFont.AscentInPixels()));
        aGc.DiscardFont();
        }
    }

CWunderlandItemPage* CWunderlandItemPage::NewL(const CCoeControl& aParent)
    {
    CWunderlandItemPage* self = new (ELeave) CWunderlandItemPage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandItemPage::CWunderlandItemPage()
    : iState(ELoading), iSpot(ESpotNone), iInstallState(EInstallNoUid), iCanOpen(EFalse)
    {
    }

void CWunderlandItemPage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iTitle = KNullDesC().AllocL();
    iDescLines = new (ELeave) CArrayFixFlat<TPtrC>(KDescLines);
    UpdateFonts();
    iList = CWunderlandAppList::NewL(*this);
    iList->SetObserver(this);
    iList->SetTitle(KRelatedTitle);
    iList->SetHeader(this);
    iStripeTimer = CPeriodic::NewL(CActive::EPriorityLow);   // after input and drawing
    }

CWunderlandItemPage::~CWunderlandItemPage()
    {
    delete iStripeTimer;   // cancels it
    delete iList;
    ClearImages();
    for (TInt i = 0; i < EInfoLines; ++i)
        {
        delete iInfo[i];
        }
    delete iDescLines;
    delete iDescWrap;
    delete iDescription;
    delete iFullDescription;
    delete iTitle;
    iBoldFont.Close();
    iTextFont.Close();
    iInfoBoldFont.Close();
    iInfoFont.Close();
    }

CWunderlandAppList& CWunderlandItemPage::List() const
    {
    return *iList;
    }

void CWunderlandItemPage::SetRetryObserver(MWunderlandRetryObserver* aObserver)
    {
    iRetryObserver = aObserver;
    }

void CWunderlandItemPage::SetItemObserver(MWunderlandItemPageObserver* aObserver)
    {
    iItemObserver = aObserver;
    }

void CWunderlandItemPage::ClearImages()
    {
    delete iIcon;
    iIcon = NULL;
    delete iIconMask;
    iIconMask = NULL;
    for (TInt i = 0; i < KMaxScreenshots; ++i)
        {
        delete iShots[i];
        iShots[i] = NULL;
        delete iShotMasks[i];
        iShotMasks[i] = NULL;
        }
    }

void CWunderlandItemPage::ResetL(const TDesC& aTitle)
    {
    HBufC* title = aTitle.AllocL();
    delete iTitle;
    iTitle = title;
    for (TInt i = 0; i < EInfoLines; ++i)
        {
        delete iInfo[i];
        iInfo[i] = NULL;
        }
    delete iDescription;
    iDescription = NULL;
    delete iFullDescription;
    iFullDescription = NULL;
    delete iDescWrap;
    iDescWrap = NULL;
    iDescLines->Reset();
    iDescCut = EFalse;
    iDescMore = EFalse;
    iRating = 0;
    iRatingCount = 0;
    iScreenshotCount = 0;
    iShotFocus = 0;
    iShotScroll = 0;
    ClearImages();
    iState = ELoading;
    iSpot = ESpotNone;
    iInstallState = EInstallNoUid;
    iCanOpen = EFalse;
    iDownload = EDownloadNone;
    iDownReceived = 0;
    iDownTotal = 0;
    UpdateStripes();
    iList->SetHighlighted(-1);
    Layout();
    iList->HeaderChanged();
    iList->ScrollToTop();
    DrawDeferred();
    }

// "391 KB", "1.2 MB"; NULL if the size is unknown.
HBufC* CWunderlandItemPage::SizeTextL(TInt aBytes)
    {
    if (aBytes < 0)
        {
        return NULL;
        }
    TBuf<24> text;
    if (aBytes < KKilo)
        {
        text.Format(KBytesFormat, aBytes);
        }
    else if (aBytes < KKilo * KKilo)
        {
        text.Format(KKiloFormat, (aBytes + KKilo / 2) / KKilo);
        }
    else
        {
        // Tenths of a megabyte, rounded; 64-bit so 2 GB doesn't overflow
        const TInt tenths = static_cast<TInt>((static_cast<TInt64>(aBytes) * 10 + KKilo * KKilo / 2)
                                              / (KKilo * KKilo));
        text.Format(KMegaFormat, tenths / 10, tenths % 10);
        }
    return text.AllocL();
    }

void CWunderlandItemPage::SetContentL(const TWunderlandContent& aContent)
    {
    // Everything new is built first, so a leave keeps the page as it was
    HBufC* title = aContent.Title().Length() > 0 ? aContent.Title().AllocLC() : iTitle->AllocLC();
    HBufC* info[EInfoLines] = { NULL, NULL, NULL, NULL };
    TInt pushed = 1;   // title
    if (aContent.Publisher().Length() > 0)
        {
        info[EInfoPublisher] = HBufC::NewLC(KByFormat().Length() + aContent.Publisher().Length());
        info[EInfoPublisher]->Des().Format(KByFormat, &aContent.Publisher());
        ++pushed;
        }
    const TDesC& typeName = aContent.TypeName();
    const TDesC& categoryName = aContent.CategoryName();
    if (typeName.Length() > 0 && categoryName.Length() > 0)
        {
        info[EInfoCategory] = HBufC::NewLC(KCategoryFormat().Length() + typeName.Length()
                                           + categoryName.Length());
        info[EInfoCategory]->Des().Format(KCategoryFormat, &typeName, &categoryName);
        ++pushed;
        }
    else if (typeName.Length() > 0 || categoryName.Length() > 0)
        {
        info[EInfoCategory] = (typeName.Length() > 0 ? typeName : categoryName).AllocLC();
        ++pushed;
        }
    info[EInfoSize] = SizeTextL(aContent.Download().Size());
    if (info[EInfoSize])
        {
        CleanupStack::PushL(info[EInfoSize]);
        ++pushed;
        }
    if (aContent.Version().Length() > 0)
        {
        info[EInfoVersion] = HBufC::NewLC(KVersionFormat().Length() + aContent.Version().Length());
        info[EInfoVersion]->Des().Format(KVersionFormat, &aContent.Version());
        ++pushed;
        }

    // The description on one line, white space collapsed
    HBufC* description = NULL;
    HBufC* fullDescription = NULL;   // as it came, for the description page
    TBool cut = EFalse;              // more text than KMaxDescription
    const TDesC& source = aContent.Description();
    if (source.Length() > 0)
        {
        description = HBufC::NewLC(KMaxDescription);
        ++pushed;
        TPtr ptr(description->Des());
        TBool space = ETrue;   // drops leading white space
        TInt i = 0;
        for (; i < source.Length() && ptr.Length() < KMaxDescription; ++i)
            {
            if (IsSpace(source[i]))
                {
                if (!space)
                    {
                    ptr.Append(' ');
                    space = ETrue;
                    }
                }
            else
                {
                ptr.Append(source[i]);
                space = EFalse;
                }
            }
        for (; i < source.Length() && !cut; ++i)
            {
            cut = !IsSpace(source[i]);   // text left over, not only white space
            }
        ptr.TrimRight();
        if (ptr.Length() == 0)
            {
            CleanupStack::PopAndDestroy(description);
            --pushed;
            description = NULL;
            }
        else
            {
            fullDescription = source.AllocLC();
            ++pushed;
            }
        }
    CleanupStack::Pop(pushed);

    delete iTitle;
    iTitle = title;
    for (TInt i = 0; i < EInfoLines; ++i)
        {
        delete iInfo[i];
        iInfo[i] = info[i];
        }
    delete iDescription;
    iDescription = description;
    delete iFullDescription;
    iFullDescription = fullDescription;
    iDescCut = cut;
    SetRating(aContent.Rating());
    iScreenshotCount = aContent.ScreenshotCount();
    if (iScreenshotCount > KMaxScreenshots)
        {
        iScreenshotCount = KMaxScreenshots;
        }
    iShotFocus = 0;
    iShotScroll = 0;
    iState = ELoaded;
    iInstallState = EInstallNoUid;   // the owner sets the real one
    iCanOpen = EFalse;

    TRAPD(err, WrapDescriptionL());
    if (err != KErrNone)
        {
        iDescLines->Reset();   // no description rather than none of the page
        iDescMore = EFalse;
        }
    if (SpotIndex(iSpot) < 0)
        {
        iSpot = ESpotNone;
        }
    Layout();
    iList->HeaderChanged();
    if (Highlighted() < 0)
        {
        SetSpot(SpotAt(0));
        }
    DrawDeferred();   // the title bar
    }

void CWunderlandItemPage::SetInstallState(TInstallState aState, TBool aCanOpen)
    {
    iInstallState = aState;
    iCanOpen = aCanOpen;
    Layout();
    iList->HeaderChanged();
    // A highlighted spot that's still there keeps the highlight, without
    // scrolling (the user may have scrolled away meanwhile)
    if (iSpot != ESpotNone && SpotIndex(iSpot) < 0)
        {
        iSpot = ESpotNone;
        SetHighlighted(0);   // the first row: a spot, or the first related item (if any)
        }
    iList->DrawDeferred();
    }

void CWunderlandItemPage::SetDownload(TDownload aDownload, TInt aReceived, TInt aTotal)
    {
    if (aDownload == EDownloadNone)
        {
        aReceived = 0;
        aTotal = 0;
        }
    else if (aDownload == EDownloadInstalling)
        {
        aReceived = aTotal = 1;   // a full bar
        }
    if (aDownload == iDownload)
        {
        const TBool redraw = iState == ELoaded
            && BarFill(aReceived, aTotal) != BarFill(iDownReceived, iDownTotal);
        iDownReceived = aReceived;
        iDownTotal = aTotal;
        if (redraw)
            {
            iList->DrawDeferred();
            }
        UpdateStripes();   // the details may have come meanwhile
        return;
        }
    // Another text, another button and the bar coming or going: laid out
    // again, as for a new install state
    iDownload = aDownload;
    iDownReceived = aReceived;
    iDownTotal = aTotal;
    SetInstallState(iInstallState, iCanOpen);
    UpdateStripes();
    }

void CWunderlandItemPage::UpdateStripes()
    {
    if (iDownload == EDownloadInstalling && iState == ELoaded)
        {
        if (!iStripeTimer->IsActive())
            {
            iStripeTimer->Start(KStripeTick, KStripeTick, TCallBack(StripeTick, this));
            }
        }
    else
        {
        iStripeTimer->Cancel();
        iStripeOffset = 0;
        }
    }

TInt CWunderlandItemPage::StripeTick(TAny* aSelf)
    {
    CWunderlandItemPage* self = static_cast<CWunderlandItemPage*>(aSelf);
    const TInt period = 2 * (Px(KBarHeight) - 2 * KBorder);   // a stripe and a gap
    self->iStripeOffset += Px(KStripeStep);
    if (period > 0)
        {
        self->iStripeOffset %= period;
        }
    self->DrawBarNow();
    return ETrue;   // CPeriodic ignores it
    }

// Redraws only the bar on each tick, not the whole page. Nothing while the
// page is hidden (an overlay covers it, or another page is shown).
void CWunderlandItemPage::DrawBarNow()
    {
    if (!IsVisible() || !iList->IsVisible() || iState != ELoaded)
        {
        return;
        }
    const TRect list(iList->Rect());
    TRect bar(BarRect());
    if (bar.IsEmpty())
        {
        return;
        }
    bar.Move(list.iTl.iX, list.iTl.iY - iList->ScrollY());   // header to window coordinates
    TRect clip(bar);
    clip.Intersection(list);   // scrolled partly or fully out of the list
    if (clip.IsEmpty())
        {
        return;
        }
    ActivateGc();
    CWindowGc& gc = SystemGc();
    RWindow& window = Window();
    window.Invalidate(clip);
    window.BeginRedraw(clip);
    gc.SetClippingRect(clip);
    DrawBar(gc, bar);
    window.EndRedraw();
    DeactivateGc();
    }

CWunderlandItemPage::TButton CWunderlandItemPage::Button() const
    {
    if (iDownload == EDownloadInstalling)
        {
        return EButtonNone;
        }
    if (iDownload != EDownloadNone)
        {
        return EButtonCancel;
        }
    switch (iInstallState)
        {
        case EInstallInstalled:
            return iCanOpen ? EButtonOpen : EButtonNone;
        case EInstallUpdate:
        case EInstallDifferent:
            return EButtonUpdate;
        case EInstallNoUid:
        case EInstallNotInstalled:
        default:
            return EButtonDownload;
        }
    }

TBool CWunderlandItemPage::ButtonHighlighted() const
    {
    return iSpot == ESpotButton && SpotIndex(ESpotButton) >= 0;
    }

const TDesC& CWunderlandItemPage::StateText() const
    {
    if (iDownload == EDownloadStarting)
        {
        return KStartingDownload;
        }
    if (iDownload == EDownloadRunning)
        {
        return KDownloading;
        }
    if (iDownload == EDownloadInstalling)
        {
        return KInstalling;
        }
    switch (iInstallState)
        {
        case EInstallNotInstalled:
            return KNotInstalled;
        case EInstallInstalled:
            return KInstalled;
        case EInstallUpdate:
            return KUpdateAvailable;
        case EInstallDifferent:
            return KDifferentVersion;
        case EInstallNoUid:
        default:
            return KNullDesC;
        }
    }

const TDesC& CWunderlandItemPage::ButtonText() const
    {
    switch (Button())
        {
        case EButtonDownload:
            return KDownload;
        case EButtonOpen:
            return KOpen;
        case EButtonUpdate:
            return KUpdate;
        case EButtonCancel:
            return KCancel;
        case EButtonNone:
        default:
            return KNullDesC;
        }
    }

void CWunderlandItemPage::SetLoadFailedL()
    {
    iState = EFailed;
    Layout();
    iList->HeaderChanged();
    }

TBool CWunderlandItemPage::CanRetry() const
    {
    return iState == EFailed;
    }

TInt CWunderlandItemPage::ScreenshotCount() const
    {
    return iScreenshotCount;
    }

const TDesC& CWunderlandItemPage::Title() const
    {
    return *iTitle;
    }

const TDesC& CWunderlandItemPage::FullDescription() const
    {
    return iFullDescription ? *iFullDescription : KNullDesC();
    }

TBool CWunderlandItemPage::DescriptionCut() const
    {
    return iDescMore && iDescLines->Count() > 0;
    }

TBool CWunderlandItemPage::DescriptionHighlighted() const
    {
    return iSpot == ESpotMore && SpotIndex(ESpotMore) >= 0;
    }

TBool CWunderlandItemPage::ReviewsHighlighted() const
    {
    return iSpot == ESpotReviews && SpotIndex(ESpotReviews) >= 0;
    }

TBool CWunderlandItemPage::HasDetails() const
    {
    return iState == ELoaded;
    }

TInt CWunderlandItemPage::Rating() const
    {
    return iRating;
    }

TInt CWunderlandItemPage::RatingCount() const
    {
    return iRatingCount;
    }

void CWunderlandItemPage::SetRating(const TWunderlandRating& aRating)
    {
    iRating = aRating.Rounded();
    iRatingCount = aRating.Count();
    iList->DrawDeferred();   // the header is drawn by the list
    }

// ---------------------------------------------------------------------------
// Rows: the header's spots, then the related items

TInt CWunderlandItemPage::SpotCount() const
    {
    if (iState != ELoaded)
        {
        return 0;
        }
    return (Button() != EButtonNone ? 1 : 0) + (DescriptionCut() ? 1 : 0)
           + 1 + (iScreenshotCount > 0 ? 1 : 0);   // the reviews are always there
    }

CWunderlandItemPage::TSpot CWunderlandItemPage::SpotAt(TInt aIndex) const
    {
    if (aIndex < 0 || aIndex >= SpotCount())
        {
        return ESpotNone;
        }
    TSpot shown[4];
    TInt count = 0;
    if (Button() != EButtonNone)
        {
        shown[count++] = ESpotButton;
        }
    if (DescriptionCut())
        {
        shown[count++] = ESpotMore;
        }
    shown[count++] = ESpotReviews;
    if (iScreenshotCount > 0)
        {
        shown[count++] = ESpotShots;
        }
    return shown[aIndex];   // aIndex < SpotCount() == count
    }

TInt CWunderlandItemPage::SpotIndex(TSpot aSpot) const
    {
    for (TInt i = SpotCount() - 1; i >= 0; --i)
        {
        if (SpotAt(i) == aSpot)
            {
            return i;
            }
        }
    return -1;
    }

TInt CWunderlandItemPage::Count() const
    {
    return SpotCount() + iList->Count();
    }

TInt CWunderlandItemPage::Highlighted() const
    {
    if (iSpot != ESpotNone)
        {
        return SpotIndex(iSpot);
        }
    const TInt row = iList->Highlighted();
    return row >= 0 ? SpotCount() + row : -1;
    }

void CWunderlandItemPage::SetHighlighted(TInt aIndex)
    {
    const TInt spots = SpotCount();
    if (aIndex >= 0 && aIndex < spots)
        {
        iList->SetHighlighted(-1);
        SetSpot(SpotAt(aIndex));
        }
    else
        {
        SetSpot(ESpotNone);
        iList->SetHighlighted(aIndex >= spots ? aIndex - spots : -1);   // -1 also for out of range
        }
    }

TBool CWunderlandItemPage::MoveHighlight(TInt aDelta)
    {
    const TInt current = Highlighted();
    if (current >= SpotCount() && aDelta > 0)
        {
        return iList->MoveHighlight(aDelta);   // also retries a failed page at the end
        }
    const TInt target = current + aDelta;
    if (current < 0 || target < 0 || target >= Count())
        {
        return EFalse;
        }
    SetHighlighted(target);
    return ETrue;
    }

void CWunderlandItemPage::SetSpot(TSpot aSpot)
    {
    if (SpotIndex(aSpot) < 0)
        {
        aSpot = ESpotNone;
        }
    if (aSpot != iSpot)
        {
        iSpot = aSpot;
        iList->DrawDeferred();   // the header is drawn by the list
        }
    if (aSpot == ESpotButton)
        {
        iList->ScrollToShow(0, iDescTop);   // the info above it too
        }
    else if (aSpot == ESpotMore)
        {
        iList->ScrollToShow(iDescTop, iReviewsTop);
        }
    else if (aSpot == ESpotReviews)
        {
        iList->ScrollToShow(iReviewsTop, iShotsTop);
        }
    else if (aSpot == ESpotShots)
        {
        iList->ScrollToShow(iShotsTop, iBoxBottom + KBorder);
        }
    }

// ---------------------------------------------------------------------------
// The screenshot row

TBool CWunderlandItemPage::ShotsHighlighted() const
    {
    return iSpot == ESpotShots && SpotIndex(ESpotShots) >= 0;
    }

TInt CWunderlandItemPage::ShotFocus() const
    {
    return iShotFocus;
    }

TBool CWunderlandItemPage::MoveShotFocus(TInt aDelta)
    {
    const TInt target = iShotFocus + aDelta;
    if (iScreenshotCount <= 0 || target < 0 || target >= iScreenshotCount)
        {
        return EFalse;
        }
    SetShotFocus(target);
    return ETrue;
    }

void CWunderlandItemPage::SetShotFocus(TInt aIndex)
    {
    if (aIndex >= iScreenshotCount)
        {
        aIndex = iScreenshotCount - 1;
        }
    if (aIndex < 0)
        {
        aIndex = 0;
        }
    iShotFocus = aIndex;
    ShowShotFocus();
    iList->DrawDeferred();   // the frame moved
    }

void CWunderlandItemPage::Thumbnail(TInt aIndex, const CFbsBitmap*& aBitmap, const CFbsBitmap*& aMask) const
    {
    aBitmap = NULL;
    aMask = NULL;
    if (aIndex >= 0 && aIndex < iScreenshotCount)
        {
        aBitmap = iShots[aIndex];
        aMask = iShotMasks[aIndex];
        }
    }

TInt CWunderlandItemPage::ShotLeft(TInt aIndex) const
    {
    return aIndex * (ShotSlotWidth() + Px(KShotGap));
    }

TInt CWunderlandItemPage::MaxShotScroll() const
    {
    if (iScreenshotCount <= 0)
        {
        return 0;
        }
    const TInt max = ShotLeft(iScreenshotCount - 1) + ShotSlotWidth() - (InnerRight() - InnerLeft());
    return max > 0 ? max : 0;
    }

void CWunderlandItemPage::SetShotScroll(TInt aScroll)
    {
    const TInt max = MaxShotScroll();
    if (aScroll > max)
        {
        aScroll = max;
        }
    if (aScroll < 0)
        {
        aScroll = 0;
        }
    if (aScroll != iShotScroll)
        {
        iShotScroll = aScroll;
        iList->DrawDeferred();
        }
    }

// As little as needed; half of the neighbour on that side shows too, so the
// row visibly goes on.
void CWunderlandItemPage::ShowShotFocus()
    {
    if (iScreenshotCount <= 0)
        {
        return;
        }
    const TInt slotW = ShotSlotWidth();
    const TInt peek = Px(KShotGap) + slotW / 2;
    const TInt width = InnerRight() - InnerLeft();
    const TInt left = ShotLeft(iShotFocus);
    if (left < iShotScroll)
        {
        SetShotScroll(left - (iShotFocus > 0 ? peek : 0));
        }
    else if (left + slotW > iShotScroll + width)
        {
        SetShotScroll(left + slotW - width + (iShotFocus < iScreenshotCount - 1 ? peek : 0));
        }
    }

TInt CWunderlandItemPage::ShotAt(const TPoint& aPos) const
    {
    if (iState != ELoaded || iScreenshotCount <= 0)
        {
        return -1;
        }
    const TInt top = iShotsTop + Px(KPad);
    if (aPos.iY < top || aPos.iY >= top + Px(KShotHeight)
        || aPos.iX < BoxLeft() + KBorder || aPos.iX >= BoxRight() - KBorder)
        {
        return -1;
        }
    const TInt x = aPos.iX - InnerLeft() + iShotScroll;
    if (x < 0)
        {
        return -1;
        }
    const TInt index = x / (ShotSlotWidth() + Px(KShotGap));
    if (index >= iScreenshotCount || x - ShotLeft(index) >= ShotSlotWidth())
        {
        return -1;   // past the last one, or in a gap
        }
    return index;
    }

TBool CWunderlandItemPage::HeaderDragStart(const TPoint& aPos)
    {
    if (iState != ELoaded || iScreenshotCount <= 0 || MaxShotScroll() <= 0
        || aPos.iY < iShotsTop || aPos.iY >= iBoxBottom)
        {
        return EFalse;
        }
    iShotDragStart = iShotScroll;
    return ETrue;
    }

void CWunderlandItemPage::HandleHeaderDrag(TInt aDeltaX)
    {
    SetShotScroll(iShotDragStart - aDeltaX);   // the row follows the finger
    }

void CWunderlandItemPage::HandleControlEventL(CCoeControl* aControl, TCoeEvent aEventType)
    {
    if (aControl == iList && aEventType == EEventStateChanged)
        {
        SetSpot(ESpotNone);   // the tapped row has the focus
        ReportEventL(EEventStateChanged);
        }
    }

// The button, a cut description (with its ">>"), the reviews and a
// screenshot take the highlight and go to the item observer.
void CWunderlandItemPage::HandleHeaderTapL(const TPoint& aPos)
    {
    if (iState == EFailed)
        {
        if (aPos.iY >= iBoxTop && iRetryObserver)
            {
            iRetryObserver->HandleRetryL(*this);
            }
        return;
        }
    if (iState != ELoaded)
        {
        return;
        }
    if (Button() != EButtonNone && ButtonRect().Contains(aPos))
        {
        SetHighlighted(SpotIndex(ESpotButton));
        if (iItemObserver)
            {
            iItemObserver->HandleItemButtonL(Button());
            }
        }
    else if (DescriptionCut() && aPos.iY >= iDescTop && aPos.iY < iReviewsTop
             && aPos.iX >= BoxLeft() && aPos.iX < BoxRight())
        {
        SetHighlighted(SpotIndex(ESpotMore));
        if (iItemObserver)
            {
            iItemObserver->HandleItemDescriptionL();
            }
        }
    else if (aPos.iY >= iReviewsTop && aPos.iY < iShotsTop
             && aPos.iX >= BoxLeft() && aPos.iX < BoxRight())
        {
        SetHighlighted(SpotIndex(ESpotReviews));
        if (iItemObserver)
            {
            iItemObserver->HandleItemReviewsL();
            }
        }
    else
        {
        const TInt shot = ShotAt(aPos);
        if (shot >= 0)
            {
            SetHighlighted(SpotIndex(ESpotShots));
            SetShotFocus(shot);
            if (iItemObserver)
                {
                iItemObserver->HandleItemScreenshotL(shot);
                }
            }
        }
    }

// ---------------------------------------------------------------------------
// Images: the icon and the screenshots

TSize CWunderlandItemPage::IconSize(TInt aRow, const TSize& aImageSize) const
    {
    if (aRow == KIconRow)
        {
        return TSize(iIconSide, iIconSide);
        }
    return FitSize(aImageSize, TSize(ShotSlotWidth(), Px(KShotHeight)));
    }

void CWunderlandItemPage::SetIcon(TInt aRow, CFbsBitmap* aBitmap, CFbsBitmap* aMask)
    {
    const TInt shot = aRow - KFirstScreenshotRow;
    if (aRow == KIconRow && aBitmap)
        {
        delete iIcon;
        iIcon = aBitmap;
        delete iIconMask;
        iIconMask = aMask;
        }
    else if (shot >= 0 && shot < iScreenshotCount && aBitmap)
        {
        delete iShots[shot];
        iShots[shot] = aBitmap;
        delete iShotMasks[shot];
        iShotMasks[shot] = aMask;
        }
    else
        {
        delete aBitmap;
        delete aMask;
        return;
        }
    iList->DrawDeferred();
    }

TInt CWunderlandItemPage::FirstVisible() const
    {
    return 0;   // the icon first, then the screenshots in order
    }

// ---------------------------------------------------------------------------
// Layout

void CWunderlandItemPage::UpdateFonts()
    {
    // Errors leave the previous (or the plain layout) font in use.
    iBoldFont.Update(EAknLogicalFontPrimaryFont, KBoldPercent, ETrue);
    iTextFont.Update(EAknLogicalFontSecondaryFont, KTextPercent, EFalse);
    iInfoBoldFont.Update(EAknLogicalFontSecondaryFont, KInfoBoldPercent, ETrue);
    iInfoFont.Update(EAknLogicalFontSecondaryFont, KInfoPercent, EFalse);
    }

const CFont* CWunderlandItemPage::InfoFont(TInt aLine) const
    {
    return aLine <= EInfoCategory ? iInfoBoldFont.Font() : iInfoFont.Font();
    }

const CFont* CWunderlandItemPage::BoldFont() const
    {
    return iBoldFont.Font();
    }

const CFont* CWunderlandItemPage::TextFont() const
    {
    return iTextFont.Font();
    }

TInt CWunderlandItemPage::BoxLeft() const
    {
    return Px(KMargin);
    }

TInt CWunderlandItemPage::BoxRight() const
    {
    return Rect().Width() - Px(KMargin);
    }

TInt CWunderlandItemPage::InnerLeft() const
    {
    return BoxLeft() + KBorder + Px(KPad);
    }

TInt CWunderlandItemPage::InnerRight() const
    {
    return BoxRight() - KBorder - Px(KPad);
    }

TRect CWunderlandItemPage::ButtonRect() const
    {
    const TDesC& text = ButtonText();
    if (text.Length() == 0)
        {
        return TRect();
        }
    const CFont* font = BoldFont();
    const TInt w = font->TextWidthInPixels(text) + 2 * Px(KButtonHPad);
    const TInt h = font->HeightInPixels() + 2 * Px(KButtonVPad);
    if (iStackedState)
        {
        // Under the install state's line, lined up with its text
        const TInt top = iStateTop + Px(KPad) + font->HeightInPixels() + Px(KStackGap);
        return TRect(InnerLeft(), top, InnerLeft() + w, top + h);
        }
    const TInt top = iStateTop + Px(KPad);
    return TRect(InnerRight() - w, top, InnerRight(), top + h);
    }

TRect CWunderlandItemPage::BarRect() const
    {
    if (iDownload == EDownloadNone)
        {
        return TRect();
        }
    return TRect(InnerLeft(), iBarTop, InnerRight(), iBarTop + Px(KBarHeight));
    }

// Inside the bar's 1-pixel outline
TInt CWunderlandItemPage::BarFill(TInt aReceived, TInt aTotal) const
    {
    const TInt width = InnerRight() - InnerLeft() - 2 * KBorder;
    if (aTotal <= 0 || aReceived <= 0 || width <= 0)
        {
        return 0;
        }
    if (aReceived >= aTotal)
        {
        return width;
        }
    return static_cast<TInt>(static_cast<TInt64>(width) * aReceived / aTotal);
    }

TInt CWunderlandItemPage::ShotSlots() const
    {
    const TInt inner = InnerRight() - InnerLeft();
    TInt slots = (inner + Px(KShotGap)) / (Px(KMinShotSlot) + Px(KShotGap));
    return slots > KMinShotSlots ? slots : KMinShotSlots;
    }

TInt CWunderlandItemPage::ShotSlotWidth() const
    {
    const TInt slots = ShotSlots();
    const TInt inner = InnerRight() - InnerLeft();
    TInt w;
    if (iScreenshotCount > slots)
        {
        // slots and a half: slots * (w + gap) + w / 2 == inner
        w = 2 * (inner - slots * Px(KShotGap)) / (2 * slots + 1);
        }
    else
        {
        w = (inner - (slots - 1) * Px(KShotGap)) / slots;
        }
    return w > 1 ? w : 1;
    }

TInt CWunderlandItemPage::InfoTextHeight() const
    {
    TInt h = 0;
    for (TInt i = 0; i < EInfoLines; ++i)
        {
        if (iInfo[i])
            {
            if (h > 0)
                {
                h += KLineGap;
                }
            h += InfoFont(i)->HeightInPixels();
            }
        }
    return h;
    }

// Five lines at most, the last one ending in "..." if the text goes on.
// The lines leave room on the right for ">>".
void CWunderlandItemPage::WrapDescriptionL()
    {
    iDescLines->Reset();
    iDescMore = EFalse;
    if (!iDescription)
        {
        return;
        }
    const CFont* font = TextFont();
    const TInt width = InnerRight() - InnerLeft() - BoldFont()->TextWidthInPixels(KMore) - Px(KMoreGap);
    if (width <= 0)
        {
        return;
        }
    // The wrap writes into its text (the "..."), so it gets a fresh copy
    // each time; the lines point into it.
    if (!iDescWrap || iDescWrap->Des().MaxLength() < iDescription->Length() + 1)
        {
        HBufC* wrap = HBufC::NewL(iDescription->Length() + 1);
        delete iDescWrap;
        iDescWrap = wrap;
        }
    TPtr wrap(iDescWrap->Des());
    wrap.Copy(*iDescription);
    CArrayFixFlat<TInt>* widths = new (ELeave) CArrayFixFlat<TInt>(KDescLines);
    CleanupStack::PushL(widths);
    for (TInt i = 0; i < KDescLines; ++i)
        {
        widths->AppendL(width);
        }
    TRAPD(err, AknTextUtils::WrapToArrayAndClipL(wrap, *widths, *font, *iDescLines));
    CleanupStack::PopAndDestroy(widths);
    if (err != KErrNone)
        {
        iDescLines->Reset();
        User::Leave(err);
        }
    // Cut: more than KMaxDescription came, or the lines end before the text
    // does (the wrap put "..." at the end of the last one)
    const TInt count = iDescLines->Count();
    if (count > 0)
        {
        const TPtrC last((*iDescLines)[count - 1]);
        const TInt end = last.Ptr() + last.Length() - wrap.Ptr();
        iDescMore = iDescCut
            || (count >= KDescLines
                && (end < wrap.Length() || (last.Length() > 0 && last[last.Length() - 1] == KEllipsis)));
        }
    }

void CWunderlandItemPage::Layout()
    {
    const TInt pad = Px(KPad);
    if (iState != ELoaded)
        {
        // Only the box, with the status line
        iIconSide = 0;
        iBoxTop = Px(KMargin);
        iStateTop = iDescTop = iReviewsTop = iShotsTop = iBoxTop + KBorder;
        iBoxBottom = iStateTop + Px(KLoadingHeight);
        iHeaderHeight = iBoxBottom + KBorder;
        return;
        }
    const TInt textH = InfoTextHeight();
    iIconSide = textH > Px(KMinIconSide) ? textH : Px(KMinIconSide);
    iBoxTop = Px(KMargin) + iIconSide + Px(KMargin);
    iStateTop = iBoxTop + KBorder;

    // The install state's text and the button, side by side if they fit;
    // one of them may be missing (not both: no button means "Installed")
    const CFont* bold = BoldFont();
    const TDesC& stateText = StateText();
    const TDesC& buttonText = ButtonText();
    const TBool hasText = stateText.Length() > 0;
    const TBool hasButton = buttonText.Length() > 0;
    iStackedState = EFalse;
    TInt stateH = 0;
    if (hasButton)
        {
        const TInt buttonW = bold->TextWidthInPixels(buttonText) + 2 * Px(KButtonHPad);
        iStackedState = hasText
            && bold->TextWidthInPixels(stateText) + pad + buttonW > InnerRight() - InnerLeft();
        stateH = bold->HeightInPixels() + 2 * Px(KButtonVPad);   // the button
        if (iStackedState)
            {
            stateH += bold->HeightInPixels() + Px(KStackGap);   // the install state above it
            }
        }
    else
        {
        stateH = bold->HeightInPixels();   // the install state alone
        }
    if (iDownload != EDownloadNone)
        {
        // The bar under the state and the button, across the box
        iBarTop = iStateTop + pad + stateH + Px(KStackGap);
        stateH += Px(KStackGap) + Px(KBarHeight);
        }
    stateH += 2 * pad;
    iDescTop = iStateTop + stateH;

    const TInt lines = iDescLines->Count();
    TInt descH = 0;
    if (lines > 0)
        {
        descH = lines * (TextFont()->HeightInPixels() + KLineGap) - KLineGap + 2 * pad;
        }
    iReviewsTop = iDescTop + descH;

    const TInt starsH = iList->StarsHeight();
    const TInt boldH = BoldFont()->HeightInPixels();
    iShotsTop = iReviewsTop + (boldH > starsH ? boldH : starsH) + 2 * pad;

    iBoxBottom = iShotsTop + (iScreenshotCount > 0 ? Px(KShotHeight) + 2 * pad : 0);
    iHeaderHeight = iBoxBottom + KBorder;
    }

TInt CWunderlandItemPage::HeaderHeight() const
    {
    return iHeaderHeight;
    }

TRect CWunderlandItemPage::HeaderRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TSize(rect.Width(), WunderlandDraw::PageHeaderHeight()));
    }

void CWunderlandItemPage::SizeChanged()
    {
    if (!iList)
        {
        return;
        }
    UpdateFonts();   // the layout fonts follow the screen layout
    TRAPD(err, WrapDescriptionL());   // for the new width
    if (err != KErrNone)
        {
        iDescLines->Reset();
        iDescMore = EFalse;
        }
    if (SpotIndex(iSpot) < 0)
        {
        iSpot = ESpotNone;   // the description is gone, or now fits
        }
    Layout();
    const TRect rect(Rect());
    iList->SetRect(TRect(rect.iTl.iX, HeaderRect().iBr.iY, rect.iBr.iX, rect.iBr.iY));
    iList->HeaderChanged();
    SetShotScroll(iShotScroll);   // clamped to the new width
    if (iSpot != ESpotNone)
        {
        SetSpot(iSpot);   // keeps it on screen
        }
    if (iSpot == ESpotShots)
        {
        ShowShotFocus();
        }
    }

TInt CWunderlandItemPage::CountComponentControls() const
    {
    return iList ? 1 : 0;
    }

CCoeControl* CWunderlandItemPage::ComponentControl(TInt aIndex) const
    {
    return aIndex == 0 ? iList : NULL;
    }

// ---------------------------------------------------------------------------
// Drawing

void CWunderlandItemPage::Draw(const TRect& /*aRect*/) const
    {
    // The list (with this page's header in it) covers the rest
    WunderlandDraw::DrawPageHeader(SystemGc(), HeaderRect(), *iTitle);
    }

// Called by the list, inside its clipping rectangle, which stays set.
void CWunderlandItemPage::DrawHeader(CWindowGc& aGc, const TRect& aRect) const
    {
    const TPoint origin(aRect.iTl);
    if (iState == ELoaded)
        {
        DrawInfo(aGc, origin);
        }
    DrawBox(aGc, origin);
    }

// The icon, and its lines beside it, centred on it as a block.
void CWunderlandItemPage::DrawInfo(CWindowGc& aGc, const TPoint& aOrigin) const
    {
    const TRect icon(TPoint(aOrigin.iX + BoxLeft(), aOrigin.iY + Px(KMargin)), TSize(iIconSide, iIconSide));
    if (iIcon)
        {
        DrawImage(aGc, iIcon, iIconMask, icon);
        }
    else
        {
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(KPlaceholderColor());
        aGc.DrawRect(icon);
        }

    const TInt left = icon.iBr.iX + Px(KInfoGap);
    const TInt width = aOrigin.iX + BoxRight() - left;
    TInt y = icon.iTl.iY + (iIconSide - InfoTextHeight()) / 2;
    for (TInt i = 0; i < EInfoLines; ++i)
        {
        if (!iInfo[i])
            {
            continue;
            }
        const CFont* font = InfoFont(i);
        DrawTextLine(aGc, *font, *iInfo[i], i <= EInfoCategory ? KTextColor() : KGreyColor(),
                     TPoint(left, y), width);
        y += font->HeightInPixels() + KLineGap;
        }
    }

void CWunderlandItemPage::DrawBox(CWindowGc& aGc, const TPoint& aOrigin) const
    {
    const TInt left = aOrigin.iX + BoxLeft();
    const TInt right = aOrigin.iX + BoxRight();
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KBorderColor());
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(KBoxColor());
    aGc.DrawRect(TRect(left, aOrigin.iY + iBoxTop, right, aOrigin.iY + iBoxBottom + KBorder));

    const TInt inLeft = left + KBorder;
    const TInt inRight = right - KBorder;
    if (iState != ELoaded)
        {
        const TRect status(inLeft + Px(KPad), aOrigin.iY + iStateTop, inRight - Px(KPad),
                           aOrigin.iY + iBoxBottom);
        WunderlandDraw::DrawStatusText(aGc, status, iState == EFailed ? KLoadFailedText() : KLoadingText());
        return;
        }
    const TRect state(inLeft, aOrigin.iY + iStateTop, inRight, aOrigin.iY + iDescTop);
    DrawState(aGc, aOrigin);
    DrawSeparator(aGc, state);
    if (iDescLines->Count() > 0)
        {
        const TRect desc(inLeft, aOrigin.iY + iDescTop, inRight, aOrigin.iY + iReviewsTop);
        DrawDescription(aGc, desc);
        DrawSeparator(aGc, desc);
        }
    const TRect reviews(inLeft, aOrigin.iY + iReviewsTop, inRight, aOrigin.iY + iShotsTop);
    DrawReviews(aGc, reviews);
    if (iScreenshotCount > 0)
        {
        DrawSeparator(aGc, reviews);
        DrawScreenshots(aGc, TRect(inLeft, aOrigin.iY + iShotsTop, inRight, aOrigin.iY + iBoxBottom));
        }
    }

// Under a section, inside the box
void CWunderlandItemPage::DrawSeparator(CWindowGc& aGc, const TRect& aSection) const
    {
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KSeparatorColor());
    const TInt y = aSection.iBr.iY - 1;
    aGc.DrawLine(TPoint(aSection.iTl.iX, y), TPoint(aSection.iBr.iX, y));   // end point excluded
    }

// The install state and the button: side by side, the texts on one
// baseline, or the button under the state when both don't fit. Either may
// be missing.
void CWunderlandItemPage::DrawState(CWindowGc& aGc, const TPoint& aOrigin) const
    {
    const TBool hasButton = ButtonText().Length() > 0;
    const TRect button(ButtonRect().iTl + aOrigin, ButtonRect().Size());
    const CFont* font = BoldFont();
    const TInt textLeft = aOrigin.iX + InnerLeft();
    TInt top;
    TInt width;
    if (iStackedState || !hasButton)
        {
        top = aOrigin.iY + iStateTop + Px(KPad);
        width = aOrigin.iX + InnerRight() - textLeft;
        }
    else
        {
        // The button's text baseline (see DrawButton), less the ascent
        const TInt baseline = WunderlandDraw::CentredBaseline(*font, button.Height());
        top = button.iTl.iY + baseline - font->AscentInPixels();
        width = button.iTl.iX - Px(KPad) - textLeft;
        }
    DrawTextLine(aGc, *font, StateText(), KTextColor(), TPoint(textLeft, top), width);   // nothing if empty
    if (hasButton)
        {
        DrawButton(aGc, button);
        }
    if (iDownload != EDownloadNone)
        {
        DrawBar(aGc, TRect(BarRect().iTl + aOrigin, BarRect().Size()));
        }
    }

// A grey track in a thin outline, filled from the left as the data comes
void CWunderlandItemPage::DrawBar(CWindowGc& aGc, const TRect& aBar) const
    {
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KBorderColor());
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(KBarTrackColor());
    aGc.DrawRect(aBar);
    const TInt fill = BarFill(iDownReceived, iDownTotal);
    if (fill > 0)
        {
        TRect filled(aBar);
        filled.Shrink(KBorder, KBorder);
        filled.iBr.iX = filled.iTl.iX + fill;
        FillGradient(aGc, filled, KButtonTopColor(), KButtonBottomColor());
        if (iDownload == EDownloadInstalling)
            {
            DrawStripes(aGc, filled);
            }
        }
    }

// Light stripes leaning right, a stripe and a gap as wide as the bar is
// high, shifted right by iStripeOffset. Clipped to aInner within the list
// (the bar may be scrolled partly out of it); the list's own clipping
// rectangle is set again afterwards, as its Draw() set it.
void CWunderlandItemPage::DrawStripes(CWindowGc& aGc, const TRect& aInner) const
    {
    const TInt h = aInner.Height();
    TRect clip(aInner);
    clip.Intersection(iList->Rect());
    if (h <= 0 || clip.IsEmpty())
        {
        return;
        }
    const TInt period = 2 * h;
    aGc.SetClippingRect(clip);
    aGc.SetPenStyle(CGraphicsContext::ENullPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(KStripeColor());
    // From far enough left that the first stripe's top reaches aInner
    for (TInt x = aInner.iTl.iX - period - h + iStripeOffset; x < aInner.iBr.iX; x += period)
        {
        TPoint corners[4];
        corners[0] = TPoint(x, aInner.iBr.iY);           // bottom left
        corners[1] = TPoint(x + h, aInner.iTl.iY);       // top left
        corners[2] = TPoint(x + 2 * h, aInner.iTl.iY);   // top right
        corners[3] = TPoint(x + h, aInner.iBr.iY);       // bottom right
        aGc.DrawPolygon(corners, 4);
        }
    aGc.SetClippingRect(iList->Rect());
    }

void CWunderlandItemPage::DrawButton(CWindowGc& aGc, const TRect& aButton) const
    {
    if (iSpot == ESpotButton)
        {
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(KButtonFrameColor());
        aGc.DrawRect(aButton);
        TRect inner(aButton);
        inner.Shrink(KFocusFrame, KFocusFrame);
        FillGradient(aGc, inner, KButtonHiTopColor(), KButtonHiBottomColor());
        }
    else
        {
        FillGradient(aGc, aButton, KButtonTopColor(), KButtonBottomColor());
        }
    const CFont* font = BoldFont();
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KButtonTextColor());
    const TInt baseline = WunderlandDraw::CentredBaseline(*font, aButton.Height());
    aGc.DrawText(ButtonText(), aButton, baseline, CGraphicsContext::ECenter);
    aGc.DiscardFont();
    }

// The wrapped lines, ">>" at the right of the last one if the text goes on.
void CWunderlandItemPage::DrawDescription(CWindowGc& aGc, const TRect& aSection) const
    {
    const TBool focused = (iSpot == ESpotMore);
    if (focused)
        {
        FillGradient(aGc, aSection, KHiTopColor(), KHiBottomColor());
        }
    const CFont* font = TextFont();
    const TInt left = aSection.iTl.iX + Px(KPad);
    const TInt right = aSection.iBr.iX - Px(KPad);
    const TInt moreW = BoldFont()->TextWidthInPixels(KMore);
    const TInt lineH = font->HeightInPixels() + KLineGap;
    TInt y = aSection.iTl.iY + Px(KPad);
    const TInt count = iDescLines->Count();
    for (TInt i = 0; i < count; ++i)
        {
        DrawTextLine(aGc, *font, (*iDescLines)[i], focused ? KHiTextColor() : KDescColor(),
                     TPoint(left, y), right - moreW - Px(KMoreGap) - left);
        if (i < count - 1)
            {
            y += lineH;
            }
        }
    if (!DescriptionCut())
        {
        return;
        }
    // Bottom aligned with the last line
    const CFont* bold = BoldFont();
    DrawTextLine(aGc, *bold, KMore, focused ? HiAccentColor() : AccentColor(),
                 TPoint(right - moreW, y + font->HeightInPixels() - bold->HeightInPixels()), moreW);
    }

// "Reviews (N)" and the stars, centred vertically; ">>" at the right,
// on the same line. Highlighted like the description.
void CWunderlandItemPage::DrawReviews(CWindowGc& aGc, const TRect& aSection) const
    {
    const TBool focused = (iSpot == ESpotReviews);
    if (focused)
        {
        FillGradient(aGc, aSection, KHiTopColor(), KHiBottomColor());
        }
    const CFont* bold = BoldFont();
    const TInt centre = (aSection.iTl.iY + aSection.iBr.iY) / 2;
    const TInt x = aSection.iTl.iX + Px(KPad);
    const TInt moreW = bold->TextWidthInPixels(KMore);
    const TInt moreLeft = aSection.iBr.iX - Px(KPad) - moreW;
    const TInt right = moreLeft - Px(KMoreGap);
    const TInt boldTop = centre - bold->HeightInPixels() / 2;
    TBuf<24> text;
    text.Format(KReviewsCount, iRatingCount);
    DrawTextLine(aGc, *bold, text, focused ? KHiTextColor() : KTextColor(), TPoint(x, boldTop), right - x);
    const TInt starX = x + bold->TextWidthInPixels(text) + Px(KStarsGap);
    if (starX + iList->StarsWidth() <= right)
        {
        iList->DrawStars(aGc, iRating, TPoint(starX, centre - iList->StarsHeight() / 2));
        }
    DrawTextLine(aGc, *bold, KMore, focused ? HiAccentColor() : AccentColor(), TPoint(moreLeft, boldTop), moreW);
    }

// One row of slots, scrolled sideways by iShotScroll and clipped to the
// inside of the box; each screenshot fitted into its slot, a grey slot
// until it's loaded. The framed one (while the row has the highlight) gets
// a blue frame around the image.
void CWunderlandItemPage::DrawScreenshots(CWindowGc& aGc, const TRect& aSection) const
    {
    const TRect listRect(iList->Rect());
    if (!aSection.Intersects(listRect))
        {
        return;
        }
    TRect clip(aSection);
    clip.Intersection(listRect);
    aGc.SetClippingRect(clip);

    const TInt slotW = ShotSlotWidth();
    const TInt slotH = Px(KShotHeight);
    const TInt top = aSection.iTl.iY + Px(KPad);
    const TInt rowLeft = aSection.iTl.iX + Px(KPad) - iShotScroll;
    const TBool framed = (iSpot == ESpotShots);
    for (TInt i = 0; i < iScreenshotCount; ++i)
        {
        const TInt x = rowLeft + ShotLeft(i);
        if (x + slotW <= aSection.iTl.iX || x >= aSection.iBr.iX)
            {
            continue;   // scrolled out of the box
            }
        const TRect slot(TPoint(x, top), TSize(slotW, slotH));
        TRect image(slot);
        if (iShots[i])
            {
            const TSize size(FitSize(iShots[i]->SizeInPixels(), slot.Size()));
            image = TRect(TPoint(slot.iTl.iX + (slotW - size.iWidth) / 2,
                                 slot.iTl.iY + (slotH - size.iHeight) / 2), size);
            DrawImage(aGc, iShots[i], iShotMasks[i], image);
            }
        else
            {
            aGc.SetPenStyle(CGraphicsContext::ENullPen);
            aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
            aGc.SetBrushColor(KPlaceholderColor());
            aGc.DrawRect(slot);
            }
        if (framed && i == iShotFocus)
            {
            aGc.SetPenStyle(CGraphicsContext::ESolidPen);
            aGc.SetPenColor(KShotFrameColor());
            aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
            const TInt frame = Px(KShotFrame);
            for (TInt f = 1; f <= frame; ++f)
                {
                TRect ring(image);
                ring.Grow(f, f);
                aGc.DrawRect(ring);
                }
            }
        }
    aGc.SetClippingRect(listRect);   // the list's own, as it was
    }
