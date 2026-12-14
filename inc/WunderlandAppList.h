// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDAPPLIST_H__
#define __WUNDERLANDAPPLIST_H__

#include <coecntrl.h>
#include "WunderlandPage.h"
#include "WunderlandDrawUtils.h"
#include "WunderlandIconLoader.h"

class CFont;
class CFbsBitmap;
class CAsyncCallBack;
class CWunderlandAppList;
class CWindowGc;

// Supplies a list's rows page by page. The list asks for the next page when
// the user scrolls near its end (see CWunderlandAppList::SetMoreAvailable).
class MWunderlandAppListLoader
    {
public:
    // Start loading the next page of aList: append its rows with AppendL(),
    // then call SetMoreAvailable() (or SetLoadFailed()). Called once per
    // page, asynchronously, never from inside a list method. A leave shows
    // the "loading failed" row.
    virtual void HandleLoadMoreL(CWunderlandAppList& aList) = 0;
    };

// Content drawn above a list's title and rows, scrolling with them (the
// details of an item page above its related items). Its coordinates are
// the list's content coordinates: 0 is the top of the unscrolled content.
class MWunderlandAppListHeader
    {
public:
    virtual TInt HeaderHeight() const = 0;   // for the list's current width
    // aRect: where the header is now (control coordinates, scrolled; may
    // reach off screen). The list's background is already drawn under it.
    virtual void DrawHeader(CWindowGc& aGc, const TRect& aRect) const = 0;
    // A tap (no drag) at aPos in header coordinates (0, 0 = its top left).
    virtual void HandleHeaderTapL(const TPoint& aPos) = 0;
    // A touch went down at aPos (header coordinates). ETrue: the header
    // scrolls sideways there (a row of screenshots), so a drag that is more
    // sideways than up/down goes to HandleHeaderDrag() instead of
    // scrolling the list.
    virtual TBool HeaderDragStart(const TPoint& aPos) = 0;
    // aDeltaX: pixels the touch has moved right since HeaderDragStart().
    virtual void HandleHeaderDrag(TInt aDeltaX) = 0;
    };

// Scrollable list of store entries in the Ovi Store style: on a very light
// grey background, an optional title ("Recommended"), then a white box with
// a margin around it holding the rows. Each row: square icon (a coloured
// placeholder with the first letter until SetIcon() gives one) on the left, then the bold app name, the grey subtitle (the category) and
// a small 1-5 star rating under each other. Rows are split by thin lines;
// the highlighted row turns dark grey. The title and the box scroll with
// the rows.
// Non-window-owning. Keys are fed by the parent (MoveHighlight); pointer
// events arrive through the parent. Reports EEventStateChanged to its
// observer when a tap highlights a row.
// Paged loading: while more rows are available, a "Loading..." row follows
// the last one and the loader is asked for the next page as soon as that row
// comes within a few rows of the screen. If a page fails, the row offers a
// retry (Down on the last row, or a tap on it).
// Optionally a header (MWunderlandAppListHeader) comes first, above the title.
class CWunderlandAppList : public CCoeControl, public MWunderlandPage,
                           public MWunderlandIconTarget
    {
public:
    static CWunderlandAppList* NewL(const CCoeControl& aParent);
    ~CWunderlandAppList();

    // Removes all rows, highlight and scroll; no more rows are expected
    // until SetMoreAvailable(ETrue).
    void Reset();
    // aSubtitle may be empty: the name and the stars are then centred alone.
    // aRating is clamped to 0..5. aId is the caller's (the store entry's id).
    void AppendL(const TDesC& aName, const TDesC& aSubtitle, TInt aRating, TInt aId = 0);
    // Removes the rows from aCount on (a page that failed halfway)
    void TruncateTo(TInt aCount);
    TInt ItemId(TInt aIndex) const;          // aId of AppendL(); 0 if out of range
    // A blue badge with a white up-arrow on row aIndex's icon (an update)
    void SetBadge(TInt aIndex, TBool aBadge);
    const TDesC& ItemName(TInt aIndex) const;   // as shown (cut to 40 characters)
    // Gives row aIndex its icon; takes ownership of both (aMask may be NULL,
    // e.g. an EGray256 alpha mask of the same size). Best drawn at
    // IconSize(); other sizes are stretched. An out-of-range index deletes them.
    void SetIcon(TInt aIndex, CFbsBitmap* aBitmap, CFbsBitmap* aMask);
    TSize IconSize() const;        // of the icon square in a row; follows the layout
    TInt FirstVisible() const;     // first row at least partly on screen; 0 if empty

    // The header above the title; NULL (the default): none. Not owned.
    void SetHeader(MWunderlandAppListHeader* aHeader);
    void HeaderChanged();          // its height or content changed: re-clamps, redraws
    // Scrolls as little as needed to show content rows aTop..aBottom (header
    // coordinates; the top wins if they don't fit).
    void ScrollToShow(TInt aTop, TInt aBottom);
    void ScrollToTop();
    TInt ScrollY() const;          // pixels the content is scrolled up

    // The rows' small rating stars, for a header to draw the same ones
    TInt StarsWidth() const;
    TInt StarsHeight() const;
    void DrawStars(CWindowGc& aGc, TInt aRating, const TPoint& aTopLeft) const;
    // Shown above the box; empty (the default): no title.
    void SetTitle(const TDesC& aTitle);

    void SetLoader(MWunderlandAppListLoader* aLoader);   // not owned; NULL: none
    // After each page (and once to start an empty list): whether the loader
    // has another page. ETrue shows the "Loading..." row.
    void SetMoreAvailable(TBool aMore);
    void SetLoadFailed();          // the requested page didn't arrive
    TBool IsLoading() const;       // a page was asked for and hasn't arrived
    // Asks for the failed page again. EFalse if no page had failed.
    TBool RetryLoad();

public: // from MWunderlandIconTarget (SetIcon and FirstVisible are above)
    TSize IconSize(TInt aRow, const TSize& aImageSize) const;   // IconSize()

public: // from MWunderlandPage
    TInt Count() const;
    TInt Highlighted() const;
    void SetHighlighted(TInt aIndex);
    TBool MoveHighlight(TInt aDelta);

public: // from CCoeControl
    void HandlePointerEventL(const TPointerEvent& aPointerEvent);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();

private:
    class TItem
        {
    public:
        TBuf<40> iName;
        TBuf<40> iSubtitle;
        TInt iRating;
        TInt iId;
        TBool iBadge;
        };

    CWunderlandAppList();
    void ConstructL(const CCoeControl& aParent);

    void UpdateFonts();   // after a layout switch; keeps the old fonts on failure
    const CFont* NameFont() const;
    const CFont* SubtitleFont() const;
    const CFont* TitleFont() const;
    TInt RowHeight() const;
    // Content coordinates (0 = top of the content, unscrolled)
    TInt HeaderHeight() const;    // 0 without a header
    TInt RowsTop() const;         // top of the first row
    TInt BoxRows() const;         // RowCount(), or 1 for the "No items" row
    TRect RowRect(TInt aRow) const;   // control coordinates, scrolled
    TInt RowCount() const;        // Count() plus the loading row, if shown
    TInt ContentHeight() const;   // margins, title, box and rows
    TInt RowAt(const TPoint& aPos) const;     // -1 if none; Count() = loading row
    TBool HasScrollBar() const;
    TInt ItemAt(const TPoint& aPos) const;   // -1 if none
    void SetScroll(TInt aScrollY);            // clamps
    void EnsureVisible(TInt aIndex);
    TBool IsLoadingRowAt(const TPoint& aPos) const;
    // Asks the loader for the next page (asynchronously) if one is
    // expected, none was asked for yet and its row is close to the screen.
    void CheckLoadMore();
    TBool NeedsMore() const;
    static TInt LoadMoreCallBack(TAny* aSelf);
    void DoLoadMore();

    void DrawRow(CWindowGc& aGc, TInt aIndex, const TRect& aRow) const;
    void DrawIcon(CWindowGc& aGc, TInt aIndex, const TRect& aRect) const;
    void DrawBadge(CWindowGc& aGc, const TRect& aIcon) const;   // on its top right corner
    void DrawRowBackground(CWindowGc& aGc, TInt aRow, const TRect& aRect, TBool aHighlighted) const;
    void DrawScrollBar(CWindowGc& aGc) const;

private:
    // Star bitmaps from the web store (star_p / star_g), 8-bit alpha masks
    CFbsBitmap* iStarOn;        // owned
    CFbsBitmap* iStarOnMask;    // owned
    CFbsBitmap* iStarOff;       // owned
    CFbsBitmap* iStarOffMask;   // owned
    RWunderlandFont iNameFont;      // primary, bold
    RWunderlandFont iSubtitleFont;  // secondary, scaled down
    RArray<TItem> iItems;
    // Parallel to iItems; NULL until SetIcon()
    RPointerArray<CFbsBitmap> iIcons;       // owned
    RPointerArray<CFbsBitmap> iIconMasks;   // owned
    TBuf<40> iTitle;
    TInt iHighlighted;
    TInt iScrollY;          // pixels scrolled from the top of the first row
    // touch tracking
    TInt iDragStartX;
    TInt iDragStartY;
    TInt iDragStartScroll;
    TBool iDragged;
    TBool iHeaderCanDrag;   // the touch went down where the header scrolls sideways
    TBool iHeaderDrag;      // the drag goes to the header (sideways)
    // paged loading
    enum TLoadState
        {
        ELoadDone,        // no more pages: no loading row
        ELoadPending,     // another page exists; not asked for yet
        ELoadRequested,   // the loader is fetching it
        ELoadFailed       // the last request failed; waits for a retry
        };
    TLoadState iLoadState;
    MWunderlandAppListLoader* iLoader;   // not owned
    MWunderlandAppListHeader* iHeader;   // not owned
    CAsyncCallBack* iLoadCallBack;       // owned; calls the loader outside list methods
    };

#endif // __WUNDERLANDAPPLIST_H__
