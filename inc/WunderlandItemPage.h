// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDITEMPAGE_H__
#define __WUNDERLANDITEMPAGE_H__

#include <coecntrl.h>
#include "WunderlandAppList.h"
#include "WunderlandDrawUtils.h"
#include "WunderlandIconLoader.h"
#include "WunderlandPage.h"

class CFbsBitmap;
class TWunderlandContent;
class TWunderlandRating;
class MWunderlandItemPageObserver;   // defined after the page

// Full-screen page of one store entry (GET /content/{id}), shown instead of
// the tab bar and its pages, like the search results:
// - the page header with the entry's name (fixed; the rest scrolls),
// - its icon with "By <publisher>", "<type> > <category>", the download
//   size and "v<version>" beside it,
// - a white box with the install state and a big button to match (see
//   SetInstallState()) or a download's progress (SetDownload()), the description cut to a few lines (">>" after
//   them if it goes on; it then opens the whole one), the
//   reviews (rating count and stars, ">>" opens the reviews page)
//   and a row of screenshots that scrolls
//   sideways when they don't all fit,
// - "Related items" (GET /content/{id}/related) in the same list as the
//   Home tab (a CWunderlandAppList; the owner fills it through List()).
// Everything above the related items is the list's scrolling header, so
// the whole page scrolls as one.
// Rows for the d-pad: the button (if there is one), the description (if
// it's cut), the reviews, the screenshots (if any), then the related items. On the
// screenshots one of them has a frame; Left/Right move it (the owner feeds
// them to MoveShotFocus()) and the row scrolls to show it. On touch the row
// also scrolls by dragging it sideways. A tapped button, cut description,
// reviews row or screenshot is reported to the item observer (the owner
// acts on OK itself, see ButtonHighlighted(), DescriptionHighlighted(),
// ReviewsHighlighted() and ShotsHighlighted()).
// Until SetContentL() the box only shows "Loading..." (or, after
// SetLoadFailedL(), a retry line: a tap retries through the retry
// observer, Down through the owner, see CanRetry()).
// The icon and the screenshots are an MWunderlandIconTarget: row 0 is the
// icon (icon_url), rows 1.. the screenshots (screenshots[].url).
// Non-window-owning. A tapped related item is reported to the observer as
// EEventStateChanged, with the item highlighted.
class CWunderlandItemPage : public CCoeControl, public MWunderlandPage,
                            public MWunderlandAppListHeader,
                            public MWunderlandIconTarget,
                            public MCoeControlObserver
    {
public:
    enum { KIconRow = 0, KFirstScreenshotRow = 1 };
    enum { KMaxScreenshots = 8 };   // more aren't loaded

    // What the box says about the entry on this phone. The text and button:
    // EInstallNoUid: none, Download; EInstallNotInstalled: "Not installed",
    // Download; EInstallInstalled: "Installed", Open (none without an app to
    // open); EInstallUpdate: "Update available", Update; EInstallDifferent:
    // "Different version available", Update.
    enum TInstallState
        {
        EInstallNoUid,           // the entry has no (valid) uid
        EInstallNotInstalled,
        EInstallInstalled,
        EInstallUpdate,          // the store's version is newer
        EInstallDifferent        // the versions differ but can't be compared
        };
    enum TButton
        {
        EButtonNone,
        EButtonDownload,
        EButtonOpen,
        EButtonUpdate,
        EButtonCancel            // stops the download (see SetDownload())
        };
    // A download of the entry, shown in the box over its install state:
    // EDownloadStarting: "Starting download" and an empty bar; EDownloadRunning:
    // "Downloading" and the bar filled to match. Both with a Cancel button.
    // EDownloadInstalling: "Installing", no button, and the bar full of
    // diagonal stripes that move slowly to the right (while it's shown).
    enum TDownload
        {
        EDownloadNone,
        EDownloadStarting,       // until the server answers
        EDownloadRunning,
        EDownloadInstalling
        };

    static CWunderlandItemPage* NewL(const CCoeControl& aParent);
    ~CWunderlandItemPage();

    CWunderlandAppList& List() const;   // the related items
    void SetRetryObserver(MWunderlandRetryObserver* aObserver);   // not owned
    void SetItemObserver(MWunderlandItemPageObserver* aObserver);   // not owned

    // A new entry: only its name (from the list it was opened from) until
    // SetContentL(). Drops the old details and images, scrolls to the top.
    void ResetL(const TDesC& aTitle);
    // The details from GET /content/{id}. If nothing is highlighted, the
    // first row (the button) takes the highlight. The install state starts
    // as EInstallNoUid.
    void SetContentL(const TWunderlandContent& aContent);
    void SetLoadFailedL();
    TBool HasDetails() const;
    TBool CanRetry() const;          // the details failed to load
    TInt ScreenshotCount() const;    // shown, at most KMaxScreenshots
    const TDesC& Title() const;      // the entry's name, as in the page header
    // The description as GET /content/{id} gave it; empty if none.
    const TDesC& FullDescription() const;
    // The description doesn't all fit in its lines: ">>" shows and it takes the highlight.
    TBool DescriptionCut() const;
    TBool DescriptionHighlighted() const;
    TBool ReviewsHighlighted() const;
    TInt Rating() const;             // the item's aggregate, 0-5 whole stars
    TInt RatingCount() const;
    void SetRating(const TWunderlandRating& aRating);

    // aCanOpen: an app is registered under the entry's UID (only matters for
    // EInstallInstalled). Re-lays out the box; a highlighted button or
    // description stays highlighted if it's still there, else the first row
    // takes the highlight.
    void SetInstallState(TInstallState aState, TBool aCanOpen);
    TButton Button() const;          // the button the state (or the download) shows
    TBool ButtonHighlighted() const;
    // aReceived of aTotal bytes (aTotal <= 0: unknown, the bar stays empty).
    // Redraws only when the text, the button or the bar's filled width
    // changes, so it can be called for every piece of data. ResetL() sets
    // EDownloadNone.
    void SetDownload(TDownload aDownload, TInt aReceived, TInt aTotal);

    // The screenshot row: the framed one, and its loaded thumbnails
    TBool ShotsHighlighted() const;
    TInt ShotFocus() const;          // 0 without screenshots
    // Moves the frame; EFalse at either end (no wrapping) or without screenshots.
    TBool MoveShotFocus(TInt aDelta);
    // Frames screenshot aIndex (clamped) and scrolls the row to show it.
    void SetShotFocus(TInt aIndex);
    // NULL until loaded (aMask may stay NULL); not transferred.
    void Thumbnail(TInt aIndex, const CFbsBitmap*& aBitmap, const CFbsBitmap*& aMask) const;

public: // from MWunderlandPage
    TInt Count() const;
    TInt Highlighted() const;
    void SetHighlighted(TInt aIndex);
    TBool MoveHighlight(TInt aDelta);

public: // from MWunderlandIconTarget
    TSize IconSize(TInt aRow, const TSize& aImageSize) const;
    void SetIcon(TInt aRow, CFbsBitmap* aBitmap, CFbsBitmap* aMask);
    TInt FirstVisible() const;

private: // from MWunderlandAppListHeader
    TInt HeaderHeight() const;
    void DrawHeader(CWindowGc& aGc, const TRect& aRect) const;
    void HandleHeaderTapL(const TPoint& aPos);
    TBool HeaderDragStart(const TPoint& aPos);
    void HandleHeaderDrag(TInt aDeltaX);

private: // from MCoeControlObserver
    void HandleControlEventL(CCoeControl* aControl, TCoeEvent aEventType);   // a tapped related item

private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();
    TInt CountComponentControls() const;
    CCoeControl* ComponentControl(TInt aIndex) const;

private:
    enum TState
        {
        ELoading,
        EFailed,
        ELoaded
        };
    // The rows of the header the d-pad can highlight, in this order, each
    // only if it's shown
    enum TSpot
        {
        ESpotButton,
        ESpotMore,       // the description and its ">>"
        ESpotReviews,    // "Reviews", the stars and ">>"
        ESpotShots,      // the screenshot row
        ESpotNone = -1
        };
    enum TInfoLine
        {
        EInfoPublisher,  // "By <publisher>"
        EInfoCategory,   // "<type> > <category>"
        EInfoSize,       // "391 KB"
        EInfoVersion,    // "v1.2"
        EInfoLines
        };

    CWunderlandItemPage();
    void ConstructL(const CCoeControl& aParent);

    TInt SpotCount() const;
    TSpot SpotAt(TInt aIndex) const;     // ESpotNone if out of range
    TInt SpotIndex(TSpot aSpot) const;   // -1 if not shown
    void SetSpot(TSpot aSpot);       // ESpotNone (or not shown): none; scrolls it into view
    const TDesC& StateText() const;  // KNullDesC: none
    const TDesC& ButtonText() const; // KNullDesC: no button
    void UpdateFonts();
    void WrapDescriptionL();         // iDescLines from iDescription, for the current width
    void Layout();                   // the header's section positions
    void ClearImages();
    static HBufC* SizeTextL(TInt aBytes);

    TRect HeaderRect() const;        // the fixed page header (title bar)
    // Header coordinates (0 = top of the list's content)
    TInt BoxLeft() const;
    TInt BoxRight() const;
    TInt InnerLeft() const;          // text inside the box
    TInt InnerRight() const;
    TRect ButtonRect() const;        // empty without a button
    TRect BarRect() const;           // the download's bar; empty without a download
    TInt BarFill(TInt aReceived, TInt aTotal) const;   // pixels of BarRect() filled
    TInt ShotSlots() const;          // screenshots that fit in one row
    // A little narrower when there are more screenshots than slots, so the
    // next one shows half
    TInt ShotSlotWidth() const;
    TInt ShotLeft(TInt aIndex) const;   // of its slot, from the row's start, unscrolled
    TInt MaxShotScroll() const;
    void SetShotScroll(TInt aScroll);   // clamps; redraws
    void ShowShotFocus();               // scrolls the row to the framed screenshot
    TInt ShotAt(const TPoint& aPos) const;   // header coordinates; -1 if none
    TInt InfoTextHeight() const;

    const CFont* BoldFont() const;
    const CFont* TextFont() const;
    const CFont* InfoFont(TInt aLine) const;   // of a TInfoLine

    void DrawInfo(CWindowGc& aGc, const TPoint& aOrigin) const;
    void DrawBox(CWindowGc& aGc, const TPoint& aOrigin) const;
    void DrawState(CWindowGc& aGc, const TPoint& aOrigin) const;
    void DrawButton(CWindowGc& aGc, const TRect& aButton) const;
    void DrawBar(CWindowGc& aGc, const TRect& aBar) const;
    void DrawStripes(CWindowGc& aGc, const TRect& aInner) const;
    void UpdateStripes();            // the timer runs only while the stripes are shown
    static TInt StripeTick(TAny* aSelf);
    void DrawBarNow();               // only the bar, straight to the window
    void DrawDescription(CWindowGc& aGc, const TRect& aSection) const;
    void DrawReviews(CWindowGc& aGc, const TRect& aSection) const;
    void DrawScreenshots(CWindowGc& aGc, const TRect& aSection) const;
    void DrawSeparator(CWindowGc& aGc, const TRect& aSection) const;

private:
    CWunderlandAppList* iList;       // owned
    MWunderlandRetryObserver* iRetryObserver;   // not owned
    MWunderlandItemPageObserver* iItemObserver; // not owned
    TState iState;
    TSpot iSpot;
    TInstallState iInstallState;
    TBool iCanOpen;
    TDownload iDownload;
    TInt iDownReceived;
    TInt iDownTotal;                 // <= 0: unknown
    CPeriodic* iStripeTimer;         // owned; moves the installing stripes
    TInt iStripeOffset;              // pixels the stripes have moved, < one period
    HBufC* iTitle;                   // owned; never NULL after ConstructL
    HBufC* iInfo[EInfoLines];        // owned; NULL: line not shown
    // The description on one line (line breaks and runs of white space made
    // single spaces), cut to what a few lines can show; NULL: none
    HBufC* iDescription;             // owned
    HBufC* iFullDescription;         // owned; as it came; NULL with iDescription
    TBool iDescCut;                  // more came than iDescription keeps
    TBool iDescMore;                 // the lines don't show all of it (from WrapDescriptionL)
    // Wrapped copy of iDescription (the wrap writes into it); iDescLines
    // point into it
    HBufC* iDescWrap;                // owned
    CArrayFixFlat<TPtrC>* iDescLines;   // owned
    TInt iRating;                    // 0-5 whole stars
    TInt iRatingCount;
    TInt iScreenshotCount;
    TInt iShotFocus;                 // the framed screenshot
    TInt iShotScroll;                // pixels the row is scrolled to the left
    TInt iShotDragStart;             // iShotScroll when a sideways drag began
    CFbsBitmap* iIcon;               // owned; NULL until loaded
    CFbsBitmap* iIconMask;           // owned
    CFbsBitmap* iShots[KMaxScreenshots];       // owned; NULL until loaded
    CFbsBitmap* iShotMasks[KMaxScreenshots];   // owned
    RWunderlandFont iBoldFont;       // primary, bold: names and labels
    RWunderlandFont iTextFont;       // secondary: description, reviews count
    RWunderlandFont iInfoBoldFont;   // secondary, bold: publisher, category
    RWunderlandFont iInfoFont;       // secondary, smaller: size, version
    // Layout, header coordinates (from Layout())
    TInt iIconSide;
    // The button under the install state instead of beside it (narrow
    // screens, where both don't fit on one line)
    TBool iStackedState;
    TInt iBoxTop;                    // outer edge of the box's top border
    TInt iStateTop;
    TInt iBarTop;                    // the download's bar (with a download)
    TInt iDescTop;                   // == iReviewsTop without a description
    TInt iReviewsTop;
    TInt iShotsTop;                  // == iBoxBottom without screenshots
    TInt iBoxBottom;                 // inner edge of the bottom border
    TInt iHeaderHeight;
    };

// Told when the item page's button or a screenshot is tapped.
class MWunderlandItemPageObserver
    {
public:
    virtual void HandleItemButtonL(CWunderlandItemPage::TButton aButton) = 0;
    // A screenshot was tapped (it's framed now).
    virtual void HandleItemScreenshotL(TInt aIndex) = 0;
    // The cut description was tapped (it's highlighted now).
    virtual void HandleItemDescriptionL() = 0;
    // The reviews row was tapped (it's highlighted now).
    virtual void HandleItemReviewsL() = 0;
    };

#endif // __WUNDERLANDITEMPAGE_H__
