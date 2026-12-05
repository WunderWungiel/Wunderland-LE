#ifndef __WUNDERLANDACCOUNTPAGE_H__
#define __WUNDERLANDACCOUNTPAGE_H__

#include <coecntrl.h>
#include <e32base.h>
#include "WunderlandCategoryList.h"
#include "WunderlandDrawUtils.h"
#include "WunderlandPage.h"

class CFont;
class CWindowGc;

// Account tab. On top, a dark grey panel: "You are not signed into
// Wunderland", a line on what an account is for, and a blue "Sign in or
// register" button. Under it a list in the Categories style in two sections:
// "My stuff" (three placeholder rows for now, then "See all", which opens
// the My stuff page) and "My account" (Settings, Terms of use, Privacy
// policy, Copyright). The page is a CWunderlandCategoryList with the panel
// as its header, so it all scrolls together. The container opens the rows
// (the legal pages in the browser).
// Rows: 0 is the button (white frame when highlighted, as the item page's
// button), then the list's rows. A tap highlights a row or the button and
// reports EEventStateChanged to the observer.
// Signed in (SetSignedInL), the panel holds only "Signed in as <username>"
// (the username bold) in the subtitle's font, with no button, and the list
// ends with "Sign out". Row 0 then doesn't exist: SetHighlighted(ERowSignIn)
// highlights the first list row instead, and Up from there leaves the page.
// Non-window-owning: lives inside the parent control's window.
class CWunderlandAccountPage : public CCoeControl, public MWunderlandPage,
                               public MCoeControlObserver, public MWunderlandListHeader
    {
public:
    // Rows of the page, as Highlighted() gives them
    enum TRow
        {
        ERowSignIn,
        ERowStuff1,      // My stuff: placeholders for now
        ERowStuff2,
        ERowStuff3,
        ERowSeeAllStuff, // the My stuff page
        ERowSettings,
        ERowTerms,
        ERowPrivacyPolicy,
        ERowCopyright,
        ERowSignOut      // signed in only
        };

    static CWunderlandAccountPage* NewL(const CCoeControl& aParent);
    ~CWunderlandAccountPage();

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

    void SetRowsL();   // the list's rows for the current state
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
    HBufC* iTitle;                          // owned; writable copy for WrapToArrayL
    CArrayFixFlat<TPtrC>* iTitleLines;      // owned; point into iTitle
    HBufC* iSubtitle;                       // owned; writable copy for WrapToArrayL
    CArrayFixFlat<TPtrC>* iSubtitleLines;   // owned; point into iSubtitle
    };

#endif // __WUNDERLANDACCOUNTPAGE_H__
