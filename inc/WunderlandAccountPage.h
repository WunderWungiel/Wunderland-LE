// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDACCOUNTPAGE_H__
#define __WUNDERLANDACCOUNTPAGE_H__

#include <coecntrl.h>
#include <e32base.h>
#include <badesca.h>
#include "WunderlandCategoryList.h"
#include "WunderlandDrawUtils.h"
#include "WunderlandPage.h"

class CFont;
class CWindowGc;
class CWunderlandMyStuff;

// Account tab. On top, a dark grey panel: "You are not signed into
// Wunderland", a line on what an account is for, and a blue "Sign in or
// register" button. Under it a list in the Categories style: with updates,
// an "Updates (n)" row with the update sign, which opens the Updates page;
// then two sections, "My stuff" and "My account" (Settings, Terms of use, Privacy policy,
// Copyright). My stuff shows the last three store apps installed without "»"
// (the update sign for an update), then "See all", which opens the My stuff
// page; or, before they're known, one
// status row ("Loading...", a failure, none installed) and no "See all".
// The page is a CWunderlandCategoryList with the panel as its header, so it
// all scrolls together. The container opens the rows (the legal pages in
// the browser).
// Row numbers (Highlighted, SetHighlighted) depend on the Updates row and
// on how many My stuff rows there are: RowAt() and IndexOf() translate.
// Rows: 0 is the button (white frame when highlighted, as the item page's
// button), then the list's rows. A tap highlights a row or the button and
// reports EEventStateChanged to the observer.
// Signed in (SetSignedInL), the panel holds only "Signed in as <username>"
// (the username bold) in the subtitle's font, with no button; My account
// starts with "My ratings", "My devices" and "Change password" and ends
// with "Sign out". Row 0 then doesn't exist: SetHighlighted(ERowSignIn)
// highlights the first list row instead, and Up from there leaves the page.
// Non-window-owning: lives inside the parent control's window.
class CWunderlandAccountPage : public CCoeControl, public MWunderlandPage,
                               public MCoeControlObserver, public MWunderlandListHeader
    {
public:
    // Kinds of rows of the page
    enum TRow
        {
        ERowSignIn,      // always index 0, signed out only
        ERowUpdates,     // the Updates page; only with updates
        ERowStuff,       // a My stuff app
        ERowStuffStatus, // My stuff's status row
        ERowSeeAllStuff, // the My stuff page
        ERowMyRatings,   // signed in only; the first row of My account
        ERowMyDevices,   // signed in only
        ERowChangePassword, // signed in only
        ERowSettings,
        ERowTerms,
        ERowPrivacyPolicy,
        ERowCopyright,
        ERowSignOut      // signed in only
        };

    // My stuff's status row
    enum TStuffStatus
        {
        EStuffLoading,
        EStuffFailed,    // opening it retries
        EStuffEmpty      // no store apps installed
        };

    static CWunderlandAccountPage* NewL(const CCoeControl& aParent);
    ~CWunderlandAccountPage();

    // My stuff: the status row instead of apps and "See all"
    void SetStuffStatusL(TStuffStatus aStatus);
    TStuffStatus StuffStatus() const;   // meaningful only while no apps are shown
    // The Updates row, if there are any; My stuff: the (up to three)
    // most recently installed apps, then "See all".
    // The highlight stays on the same kind of row.
    void SetStuffL(const CWunderlandMyStuff& aStuff);
    // The kind of row at aIndex (as Highlighted() gives it); for ERowStuff,
    // aStuff is which app (0-2). ERowSignIn for an index out of range.
    TRow RowAt(TInt aIndex, TInt& aStuff) const;
    // The index of the first row of kind aRow; KErrNotFound if not shown.
    TInt IndexOf(TRow aRow) const;

    // The panel and the list for a signed-in user, or back to the sign-in
    // button. Changing state removes the highlight; a new username for a
    // user already signed in only redraws the panel.
    void SetSignedInL(const TDesC& aUsername);
    void SetSignedOutL();
    TBool IsSignedIn() const;
    const TDesC& Username() const;   // KNullDesC when signed out

public: // from MWunderlandPage
    TInt Count() const;
    TInt Highlighted() const;
    void SetHighlighted(TInt aIndex);
    TBool MoveHighlight(TInt aDelta);

private: // from CCoeControl
    void SizeChanged();
    TInt CountComponentControls() const;
    CCoeControl* ComponentControl(TInt aIndex) const;

private: // from MCoeControlObserver
    void HandleControlEventL(CCoeControl* aControl, TCoeEvent aEventType);

private: // from MWunderlandListHeader
    TInt ListHeaderHeight() const;
    void DrawListHeader(CWindowGc& aGc, const TRect& aRect) const;
    void HandleListHeaderTapL(const TPoint& aPos, const TRect& aRect);

private:
    CWunderlandAccountPage();
    void ConstructL(const CCoeControl& aParent);

    void SetRowsL();   // the list's rows for the current state; no highlight
    // aKind, aStuff: what RowAt() said of the highlighted row before the
    // rows' data changed
    void SetRowsKeepingHighlightL(TRow aKind, TInt aStuff);
    TInt StuffRows() const;   // list rows of My stuff, "See all" not counted
    TInt FirstRow() const;   // the first row that can take the highlight
    void UpdateFonts();
    void WrapTextL();
    void WrapL(HBufC& aBuf, const TDesC& aText, const CFont& aFont, CArrayFixFlat<TPtrC>& aLines);
    TInt TextWidth() const;
    TInt TitleLineHeight() const;
    TInt SubtitleLineHeight() const;
    // The button in a header whose top left corner is aOrigin
    TRect ButtonRect(const TPoint& aOrigin) const;
    void DrawLines(CWindowGc& aGc, const CArrayFixFlat<TPtrC>& aLines, const CFont& aFont,
                   const TRgb& aColor, TInt aLeft, TInt aLineHeight, TInt& aTop) const;
    void DrawButton(CWindowGc& aGc, const TRect& aButton) const;
    void DrawSignedIn(CWindowGc& aGc, const TRect& aRect) const;

private:
    CWunderlandCategoryList* iList;         // owned; the whole page, the panel as its header
    TBool iButtonHighlighted;
    RWunderlandFont iTitleFont;
    RWunderlandFont iSubtitleFont;
    RWunderlandFont iButtonFont;
    RWunderlandFont iUsernameFont;          // the subtitle's font, bold
    HBufC* iUsername;                       // owned; NULL: signed out
    enum { KStuffPreviewRows = 3 };
    CDesCArrayFlat* iStuffNames;             // owned; empty: the status row
    TUint iStuffFlags[KStuffPreviewRows];   // row flags, parallel to iStuffNames
    TInt iStuffUpdates;                     // for the Updates row; 0: no row
    TStuffStatus iStuffStatus;
    HBufC* iTitle;                          // owned; writable copy for WrapToArrayL
    CArrayFixFlat<TPtrC>* iTitleLines;      // owned; point into iTitle
    HBufC* iSubtitle;                       // owned; writable copy for WrapToArrayL
    CArrayFixFlat<TPtrC>* iSubtitleLines;   // owned; point into iSubtitle
    };

#endif // __WUNDERLANDACCOUNTPAGE_H__
