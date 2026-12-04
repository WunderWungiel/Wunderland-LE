#ifndef __WUNDERLANDACCOUNTPAGE_H__
#define __WUNDERLANDACCOUNTPAGE_H__

#include <coecntrl.h>
#include <e32base.h>
#include "WunderlandDrawUtils.h"
#include "WunderlandPage.h"

class CFont;
class CWindowGc;

// Account tab. On top, a dark grey panel: "You are not signed into
// Wunderland", a line on what an account is for, and a blue "Sign in or
// register" button (it does nothing yet). White below.
// The button is the page's only row: Down from the tab bar highlights it
// (white frame, as the item page's button). A tap highlights it too and
// reports EEventStateChanged to the observer.
// Non-window-owning: lives inside the parent control's window.
class CWunderlandAccountPage : public CCoeControl, public MWunderlandPage
    {
public:
    static CWunderlandAccountPage* NewL(const CCoeControl& aParent);
    ~CWunderlandAccountPage();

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
    CWunderlandAccountPage();
    void ConstructL(const CCoeControl& aParent);

    void UpdateFonts();
    void WrapTextL();
    void WrapL(HBufC& aBuf, const TDesC& aText, const CFont& aFont, CArrayFixFlat<TPtrC>& aLines);
    TInt TextWidth() const;
    TInt TitleLineHeight() const;
    TInt SubtitleLineHeight() const;
    void DrawLines(CWindowGc& aGc, const CArrayFixFlat<TPtrC>& aLines, const CFont& aFont,
                   const TRgb& aColor, TInt aLineHeight, TInt& aTop) const;
    TRect PanelRect() const;
    TRect ButtonRect() const;
    void DrawButton(CWindowGc& aGc) const;

private:
    TBool iHighlighted;
    RWunderlandFont iTitleFont;
    RWunderlandFont iSubtitleFont;
    RWunderlandFont iButtonFont;
    HBufC* iTitle;                          // owned; writable copy for WrapToArrayL
    CArrayFixFlat<TPtrC>* iTitleLines;      // owned; point into iTitle
    HBufC* iSubtitle;                       // owned; writable copy for WrapToArrayL
    CArrayFixFlat<TPtrC>* iSubtitleLines;   // owned; point into iSubtitle
    };

#endif // __WUNDERLANDACCOUNTPAGE_H__
