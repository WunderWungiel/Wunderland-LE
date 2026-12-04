#ifndef __WUNDERLANDSIGNINPAGE_H__
#define __WUNDERLANDSIGNINPAGE_H__

#include <coecntrl.h>
#include <e32base.h>
#include <gdi.h>
#include "WunderlandDrawUtils.h"
#include "WunderlandPage.h"

class CEikEdwin;
class CEikSecretEditor;
class CFont;
class CWindowGc;

const TInt KWunderlandMaxEmail = 100;     // characters in the e-mail field
const TInt KWunderlandMaxPassword = 32;   // the secret editor's own limit (EMaxSecEdBufLength)

// Sign-in page, full-screen (opened from the Account tab's "Sign in or
// register" button, like Ovi Store's Nokia account page): a light grey
// "Account" header bar, then on white "Sign up for a Wunderland account to
// unlock more features.", a grey "Create a Wunderland account" button, "If
// you already have a Wunderland account, please sign in.", the E-mail and
// Password fields (a CEikEdwin and a CEikSecretEditor) and an underlined
// "Forgot your password?" link. The header stays put; the rest scrolls.
// Sign in / Cancel are the softkeys (the container's). The button and the
// link do nothing yet.
// Rows (TRow), d-pad Up/Down without wrapping. A highlighted field is being
// edited (cursor, input); Left/Right and the other keys go to its editor.
// Touch: a tap on a field edits it, on the button or link highlights it;
// dragging scrolls (and ends editing if the field scrolls out of view).
// A field that isn't fully below the header is drawn by the page (its text,
// or one '*' per password character) and its editor is hidden, so an editor
// never draws over the header.
// Non-window-owning: lives inside the parent control's window.
class CWunderlandSignInPage : public CCoeControl, public MWunderlandPage
    {
public:
    enum TRow
        {
        ERowCreate,
        ERowEmail,
        ERowPassword,
        ERowForgot,
        ERowCount
        };

    static CWunderlandSignInPage* NewL(const CCoeControl& aParent);
    ~CWunderlandSignInPage();

    // Empties the password, removes the highlight, scrolls to the top. The
    // e-mail address stays.
    void Reset();

public: // from MWunderlandPage
    TInt Count() const;
    TInt Highlighted() const;
    void SetHighlighted(TInt aIndex);
    TBool MoveHighlight(TInt aDelta);

public: // from CCoeControl
    void ActivateL();
    TKeyResponse OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType);
    void HandlePointerEventL(const TPointerEvent& aPointerEvent);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();
    TInt CountComponentControls() const;
    CCoeControl* ComponentControl(TInt aIndex) const;

private:
    CWunderlandSignInPage();
    void ConstructL(const CCoeControl& aParent);

    void UpdateFonts();
    void WrapTextL();
    void WrapL(HBufC& aBuf, const TDesC& aText, const CFont& aFont, CArrayFixFlat<TPtrC>& aLines);
    void UpdateEditorFormatL();   // the edwin's font and colours
    void SetUpSecretEditorL();    // the password field's colours, no skin background

    // Geometry. Content coordinates: y from the top of the unscrolled body.
    TRect HeaderRect() const;
    TRect BodyRect() const;       // below the header
    TInt TextWidth() const;
    TInt HeadingLineHeight() const;
    TInt BodyLineHeight() const;
    TInt ButtonHeight() const;
    TInt FieldHeight() const;
    TInt RowTop(TInt aRow) const;      // of the button, a field box or the link line
    TInt RowHeight(TInt aRow) const;
    TInt LabelTop(TInt aRow) const;    // of a field's label
    TInt ContentHeight() const;
    TRect RowRect(TInt aRow) const;    // on screen, scrolled
    TRect LinkRect() const;            // on screen: the link text only
    TRect EditorRect(const TRect& aField) const;
    TInt RowAt(const TPoint& aPos) const;   // -1 if none
    void SetScroll(TInt aScrollY);          // clamps; lays out the editors
    void EnsureVisible(TInt aRow);
    void LayoutEditors();                   // positions, visibility, focus
    const CFont* BodyFont() const;          // info text, labels, fields, link
    const CFont* ButtonFont() const;
    TBool IsFieldShown(TInt aRow) const;    // its editor is visible
    CCoeControl* Editor(TInt aRow) const;   // NULL for the button and the link
    void FocusEditors();

    void DrawLines(CWindowGc& aGc, const CArrayFixFlat<TPtrC>& aLines, const CFont& aFont,
                   const TRgb& aColor, TInt aLeft, TInt aLineHeight, TInt aTop) const;
    void DrawButton(CWindowGc& aGc) const;
    void DrawField(CWindowGc& aGc, TInt aRow, const TDesC& aLabel) const;
    void DrawLink(CWindowGc& aGc) const;
    void DrawScrollBar(CWindowGc& aGc) const;

private:
    CEikEdwin* iEmail;                      // owned
    CEikSecretEditor* iPassword;            // owned
    TFontSpec iEmailFontSpec;               // the font the edwin's format was made for
    TBool iEmailFontSet;                    // iEmailFontSpec is valid
    TInt iHighlighted;                      // TRow; -1: none
    TInt iScrollY;                          // pixels scrolled from the top of the body
    RWunderlandFont iHeadingFont;
    HBufC* iHeading;                        // owned; writable copy for WrapToArrayL
    CArrayFixFlat<TPtrC>* iHeadingLines;    // owned; point into iHeading
    HBufC* iInfo;                           // owned; writable copy for WrapToArrayL
    CArrayFixFlat<TPtrC>* iInfoLines;       // owned; point into iInfo
    // touch tracking
    TInt iDragStartY;
    TInt iDragStartScroll;
    TBool iDragged;
    };

#endif // __WUNDERLANDSIGNINPAGE_H__
