// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDCATEGORYLIST_H__
#define __WUNDERLANDCATEGORYLIST_H__

#include <coecntrl.h>
#include "WunderlandPage.h"

class CFont;
class CDesC16ArrayFlat;
class CWindowGc;

// Content drawn above a CWunderlandCategoryList's heading, scrolling with it
// (the Account tab's sign-in panel).
class MWunderlandListHeader
    {
public:
    virtual TInt ListHeaderHeight() const = 0;
    // aRect: where the header is now, in window coordinates (may be partly scrolled out).
    virtual void DrawListHeader(CWindowGc& aGc, const TRect& aRect) const = 0;
    // A tap (no drag) inside the header.
    virtual void HandleListHeaderTapL(const TPoint& aPos, const TRect& aRect) = 0;
    };

// Categories page in the Ovi Store style: a grey bold "Categories" (large on nHD)
// heading, then one thick row per entry (content types for now). Rows are rounded
// boxes inset from the edges, left-aligned with the heading: dark grey bold
// name on the left, "»" on the right. The highlighted row turns dark grey
// like the focused tab. The whole page scrolls when it doesn't fit.
// Non-window-owning. Keys are fed by the parent (MoveHighlight); pointer
// events arrive through the parent. Reports EEventStateChanged to its
// observer when a tap highlights a row.
// A grey status line ("Loading...", "Loading failed...") can follow the
// rows; a tap on a retry status goes to the retry observer.
// The heading text can be changed (SetTitleL), and an MWunderlandListHeader
// can add content above it.
// A row can carry a detail ("1.2 GB free"), drawn right-aligned in a
// smaller grey font. As a choice list (SetChoiceMode) the rows have no "»";
// the chosen row has a dot on the right instead.
// A row can go without its "»", or have the blue update sign in its place
// or, larger, left of its name.
// More headings can split the rows into sections (AppendHeadingL): each is
// drawn like the first one, on one line, above the next row appended.
// Without a heading of its own (SetTitleL(KNullDesC)) the page starts with
// the first row, or with that row's section heading.
class CWunderlandCategoryList : public CCoeControl, public MWunderlandPage
    {
public:
    // Flags of a row (AppendL)
    enum TRowFlag
        {
        ERowNoChevron = 0x01,     // no "»" on the right
        ERowUpdateBadge = 0x02,   // the update sign on the right, instead of the "»"
        ERowUpdateIcon = 0x04     // the update sign, larger, left of the name
        };

    static CWunderlandCategoryList* NewL(const CCoeControl& aParent);
    ~CWunderlandCategoryList();

    void Reset();   // removes all rows, highlight and scroll (not the status)
    void AppendL(const TDesC& aName);
    void AppendL(const TDesC& aName, const TDesC& aDetail);
    void AppendL(const TDesC& aName, const TDesC& aDetail, TUint aFlags);   // TRowFlag bits
    // A section heading above the row appended next (in the heading's font,
    // on one line). Row numbers don't count headings.
    void AppendHeadingL(const TDesC& aTitle);
    void SetChoiceMode(TBool aChoice);   // EFalse (rows with "»") by default
    void SetChosen(TInt aIndex);         // the dotted row; -1: none
    void SetTitleL(const TDesC& aTitle);              // the heading; "Categories" by default, empty: none
    void SetHeader(MWunderlandListHeader* aHeader);   // not owned; NULL: none
    void ScrollToTop();

    // KNullDesC hides the line. aRetry: a tap on it calls the retry observer.
    void SetStatusL(const TDesC& aText, TBool aRetry = EFalse);
    TBool CanRetry() const;   // a retry status is shown
    void SetRetryObserver(MWunderlandRetryObserver* aObserver);   // not owned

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
    CWunderlandCategoryList();
    void ConstructL(const CCoeControl& aParent);

    const CFont* HeadingFont() const;
    const CFont* RowFont() const;
    const CFont* DetailFont() const;
    // Content coordinates: y from the top of the unscrolled page
    TInt HeaderHeight() const;    // of iHeader; 0 without one
    TInt HeadingHeight() const;
    TInt SectionHeadingHeight() const;       // of one AppendHeadingL() heading
    TInt HeadingsBefore(TInt aIndex) const;  // section headings above row aIndex
    TBool StartsSection(TInt aIndex) const;  // a section heading is right above row aIndex
    void WrapTitleL();   // iTitleLines for the width now
    TInt RowHeight() const;
    TInt RowTop(TInt aIndex) const;
    TInt ContentHeight() const;
    TBool HasScrollBar() const;
    TInt ItemAt(const TPoint& aPos) const;   // -1 if none
    TBool IsStatusAt(const TPoint& aPos) const;
    void SetScroll(TInt aScrollY);            // clamps
    void EnsureVisible(TInt aIndex);

    void DrawRow(CWindowGc& aGc, TInt aIndex, const TRect& aRow) const;
    void DrawScrollBar(CWindowGc& aGc) const;

private:
    CDesC16ArrayFlat* iItems;   // owned
    CDesC16ArrayFlat* iDetails; // owned; parallel to iItems, empty: none
    RArray<TUint> iFlags;       // parallel to iItems: TRowFlag bits
    CDesC16ArrayFlat* iHeadings;   // owned; the section headings, top down
    RArray<TInt> iHeadingRows;  // parallel to iHeadings: the row each one is above
    TBool iChoice;
    TInt iChosen;
    HBufC* iTitle;              // owned
    HBufC* iTitleWrap;          // owned; writable copy of iTitle the lines point into (see WrapTitleL)
    CArrayFixFlat<TPtrC>* iTitleLines;   // owned; iTitle wrapped to the rows' width; empty: not yet
    MWunderlandListHeader* iHeader;   // not owned
    HBufC* iStatus;             // owned; NULL: no status line
    TBool iRetry;
    MWunderlandRetryObserver* iRetryObserver;   // not owned
    TInt iHighlighted;
    TInt iScrollY;              // pixels scrolled from the top of the page
    // touch tracking
    TInt iDragStartY;
    TInt iDragStartScroll;
    TBool iDragged;
    };

#endif // __WUNDERLANDCATEGORYLIST_H__
