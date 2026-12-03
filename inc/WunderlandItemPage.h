#ifndef __WUNDERLANDITEMPAGE_H__
#define __WUNDERLANDITEMPAGE_H__

#include <coecntrl.h>
#include "WunderlandAppList.h"
#include "WunderlandDrawUtils.h"
#include "WunderlandIconLoader.h"
#include "WunderlandPage.h"

class CFbsBitmap;
class TWunderlandContent;

// Full-screen page of one store entry (GET /content/{id}), shown instead of
// the tab bar and its pages, like the search results:
// - the page header with the entry's name (fixed; the rest scrolls),
// - its icon with "By <publisher>", "<type> > <category>", the download
//   size and "v<version>" beside it,
// - a white box with the install state ("Not installed" for now) and a big
//   Download button, the description cut to a few lines with ">>", the
//   reviews (number of ratings and the stars) and a row of screenshots,
// - "Related items" (GET /content/{id}/related) in the same list as the
//   Home tab (a CWunderlandAppList; the owner fills it through List()).
// Everything above the related items is the list's scrolling header, so
// the whole page scrolls as one.
// Rows for the d-pad: the Download button, the description (if any), then
// the related items. Download and ">>" do nothing yet; nor do the
// screenshots.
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

    static CWunderlandItemPage* NewL(const CCoeControl& aParent);
    ~CWunderlandItemPage();

    CWunderlandAppList& List() const;   // the related items
    void SetRetryObserver(MWunderlandRetryObserver* aObserver);   // not owned

    // A new entry: only its name (from the list it was opened from) until
    // SetContentL(). Drops the old details and images, scrolls to the top.
    void ResetL(const TDesC& aTitle);
    // The details from GET /content/{id}. If nothing is highlighted, the
    // Download button takes the highlight.
    void SetContentL(const TWunderlandContent& aContent);
    void SetLoadFailedL();
    TBool CanRetry() const;          // the details failed to load
    TInt ScreenshotCount() const;    // shown, at most KMaxScreenshots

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
    // The rows of the header the d-pad can highlight
    enum TSpot
        {
        ESpotDownload,
        ESpotMore,       // the description and its ">>"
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
    void SetSpot(TInt aSpot);        // ESpotNone: none; scrolls it into view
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
    TRect ButtonRect() const;
    TInt ShotSlots() const;          // screenshots that fit in one row
    TInt ShotSlotWidth() const;
    TInt InfoTextHeight() const;

    const CFont* BoldFont() const;
    const CFont* TextFont() const;
    const CFont* InfoFont(TInt aLine) const;   // of a TInfoLine

    void DrawInfo(CWindowGc& aGc, const TPoint& aOrigin) const;
    void DrawBox(CWindowGc& aGc, const TPoint& aOrigin) const;
    void DrawState(CWindowGc& aGc, const TPoint& aOrigin) const;
    void DrawButton(CWindowGc& aGc, const TRect& aButton) const;
    void DrawDescription(CWindowGc& aGc, const TRect& aSection) const;
    void DrawReviews(CWindowGc& aGc, const TRect& aSection) const;
    void DrawScreenshots(CWindowGc& aGc, const TRect& aSection) const;
    void DrawSeparator(CWindowGc& aGc, const TRect& aSection) const;
    static void DrawImage(CWindowGc& aGc, const CFbsBitmap* aBitmap, const CFbsBitmap* aMask,
                          const TRect& aRect);

private:
    CWunderlandAppList* iList;       // owned
    MWunderlandRetryObserver* iRetryObserver;   // not owned
    TState iState;
    TInt iSpot;                      // TSpot
    HBufC* iTitle;                   // owned; never NULL after ConstructL
    HBufC* iInfo[EInfoLines];        // owned; NULL: line not shown
    // The description on one line (line breaks and runs of white space made
    // single spaces), cut to what a few lines can show; NULL: none
    HBufC* iDescription;             // owned
    // Wrapped copy of iDescription (the wrap writes into it); iDescLines
    // point into it
    HBufC* iDescWrap;                // owned
    CArrayFixFlat<TPtrC>* iDescLines;   // owned
    TInt iRating;                    // 0-5 whole stars
    TInt iRatingCount;
    TInt iScreenshotCount;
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
    // The Download button under the install state instead of beside it
    // (narrow screens, where both don't fit on one line)
    TBool iStackedState;
    TInt iBoxTop;                    // outer edge of the box's top border
    TInt iStateTop;
    TInt iDescTop;                   // == iReviewsTop without a description
    TInt iReviewsTop;
    TInt iShotsTop;                  // == iBoxBottom without screenshots
    TInt iBoxBottom;                 // inner edge of the bottom border
    TInt iHeaderHeight;
    };

#endif // __WUNDERLANDITEMPAGE_H__
