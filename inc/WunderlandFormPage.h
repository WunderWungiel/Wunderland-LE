// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDFORMPAGE_H__
#define __WUNDERLANDFORMPAGE_H__

#include <coecntrl.h>
#include <e32base.h>
#include <gdi.h>
#include "WunderlandDrawUtils.h"
#include "WunderlandPage.h"

class CEikEdwin;
class CEikSecretEditor;
class CFont;
class CWindowGc;

// The store's rules (Wunderland-Store wunderland/accounts.py): a username is
// 7 or more ASCII letters and digits, an e-mail address is ASCII, a password
// is at most 72 bytes in UTF-8. The store sets no maximum for the first two.
const TInt KWunderlandMaxEmail = 254;     // the longest address mail can carry (RFC 5321)
const TInt KWunderlandMaxUsername = 64;   // as long as the Account tab shows (KWunderlandMaxAccountName)
const TInt KWunderlandMaxPassword = 32;   // the secret editor's own limit (EMaxSecEdBufLength)
const TInt KWunderlandMaxPasswordBytes = 72;   // the store's limit, in UTF-8 (bcrypt ignores the rest)

// A full-screen account form: a light grey header bar with the form's title,
// then on the page's grey a column of items (TForm picks which):
// - Sign in ("Account", opened from the Account tab's "Sign in or register"
//   button, like Ovi Store's Nokia account page): "Sign up for a Wunderland
//   account to unlock more features." (bold), a grey "Create a Wunderland
//   account" button, "If you already have a Wunderland account, please sign
//   in.", the E-mail and Password fields and an underlined "Forgot your
//   password?" link. Rows: TSignInRow.
// - Sign up ("Sign up", opened from that button): the Username, E-mail and
//   Password fields, then "By registering you accept the terms of use. The
//   privacy policy says what we keep about you." (the web store's register
//   page) and under it "Terms of use" and "Privacy policy" links (the API
//   asks for both there). Rows: TSignUpRow.
// The header stays put; the rest scrolls. The softkeys are the container's.
// Fields are CEikEdwins (username, e-mail) and a CEikSecretEditor (password).
// The rows (button, fields, link) take the highlight, d-pad Up/Down without
// wrapping. A highlighted field is being edited (cursor, input); Left/Right
// and the other keys go to its editor. OK in a field goes on to the next
// field. OK on the button or the link, or a tap on it, reports
// EEventStateChanged to the observer (Highlighted() says which row).
// Touch: a tap on a field edits it; dragging scrolls (and ends editing if
// the field scrolls out of view).
// A field that isn't fully below the header (or a hidden page) has its
// editor hidden, and the page draws the field's text (one '*' per password
// character), so an editor never draws over the header.
// Non-window-owning: lives inside the parent control's window.
class CWunderlandFormPage : public CCoeControl, public MWunderlandPage
    {
public:
    enum TForm
        {
        EFormSignIn,
        EFormSignUp,
        EFormChangePassword
        };
    enum TSignInRow
        {
        ESignInCreate,
        ESignInEmail,
        ESignInPassword,
        ESignInForgot
        };
    enum TSignUpRow
        {
        ESignUpUsername,
        ESignUpEmail,
        ESignUpPassword,
        ESignUpTerms,
        ESignUpPrivacy
        };
    enum TChangePasswordRow
        {
        EChangeCurrent,
        EChangeNew,
        EChangeConfirm
        };

    static CWunderlandFormPage* NewL(const CCoeControl& aParent, TForm aForm);
    ~CWunderlandFormPage();

    // Empties the password fields, removes the highlight, scrolls to the top.
    // The other fields keep their text.
    void Reset();
    // Empties the password field row aRow; does nothing for any other row.
    void ClearField(TInt aRow);
    // The text of field row aRow (a TSignInRow, TSignUpRow or
    // TChangePasswordRow), cut to
    // aText's MaxLength(); empty for a row that isn't a field.
    void GetFieldText(TInt aRow, TDes& aText) const;
    // Puts aText into the username or e-mail field row aRow (cut to the
    // field's limit); does nothing for any other row.
    void SetFieldTextL(TInt aRow, const TDesC& aText);

public: // from MWunderlandPage
    TInt Count() const;
    TInt Highlighted() const;
    void SetHighlighted(TInt aIndex);
    TBool MoveHighlight(TInt aDelta);

public: // from CCoeControl
    void ActivateL();
    void MakeVisible(TBool aVisible);
    TKeyResponse OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType);
    void HandlePointerEventL(const TPointerEvent& aPointerEvent);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();
    TInt CountComponentControls() const;
    CCoeControl* ComponentControl(TInt aIndex) const;

private:
    enum TItemKind
        {
        EItemText,     // wrapped, not a row
        EItemButton,
        EItemField,
        EItemLink
        };
    enum TFieldKind
        {
        EFieldUsername,
        EFieldEmail,
        EFieldPassword
        };
    // One item of the column. The owned parts are freed by the page's
    // destructor (the array holds copies).
    class TItem
        {
    public:
        TItem();
    public:
        TInt iKind;                       // TItemKind
        TInt iField;                      // TFieldKind, for a field
        TPtrC iText;                      // the text, button text, field label or link text
        TBool iHeading;                   // a text in the heading font
        TInt iGap;                        // design pixels above the item (or the field's label)
        HBufC* iBuf;                      // text: owned; writable copy for WrapToArrayL
        CArrayFixFlat<TPtrC>* iLines;     // text: owned; point into iBuf
        CEikEdwin* iEdwin;                // username/e-mail field: owned
        CEikSecretEditor* iSecret;        // password field: owned
        TFontSpec iFontSpec;              // the font the edwin's format was made for
        TBool iFontSet;                   // iFontSpec is valid
        // Layout, content coordinates (y from the top of the unscrolled body)
        TInt iTop;                        // of the text, button, field box or link line
        TInt iHeight;
        TInt iLabelTop;                   // a field's label
        };

    CWunderlandFormPage(TForm aForm);
    void ConstructL(const CCoeControl& aParent);
    void AddTextL(const TDesC& aText, TBool aHeading, TInt aGap);
    void AddRowL(TInt aKind, const TDesC& aText, TInt aGap);
    void AddFieldL(TInt aField, const TDesC& aLabel, TInt aGap);
    void ConstructEdwinL(CEikEdwin& aEdwin, TInt aField);

    void UpdateFonts();
    void WrapTextL();
    void WrapL(HBufC& aBuf, const TDesC& aText, const CFont& aFont, CArrayFixFlat<TPtrC>& aLines);
    void UpdateEditorFormatsL();  // the edwins' font and colours
    void SetUpEditorsL();         // the editors' colours, no skin background
    void LayOutItems();           // the items' tops and heights; iContentHeight

    // Geometry
    TRect HeaderRect() const;
    TRect BodyRect() const;       // below the header
    TInt TextWidth() const;
    TInt HeadingLineHeight() const;
    TInt BodyLineHeight() const;
    TInt ButtonHeight() const;
    TInt FieldHeight() const;
    const TItem& RowItem(TInt aRow) const;
    TRect ItemRect(const TItem& aItem) const;   // on screen, scrolled
    TRect LinkRect(const TItem& aItem) const;   // on screen: the link text only
    TRect EditorRect(const TRect& aField) const;
    TInt RowAt(const TPoint& aPos) const;       // -1 if none
    void SetScroll(TInt aScrollY);              // clamps; lays out the editors
    void EnsureVisible(TInt aRow);
    void LayoutEditors();                       // positions, visibility, focus
    const CFont* BodyFont() const;              // texts, labels, fields, link
    const CFont* ButtonFont() const;
    CCoeControl* Editor(const TItem& aItem) const;   // NULL if not a field
    CCoeControl* RowEditor(TInt aRow) const;         // NULL if not a field or no row
    TBool IsRowField(TInt aRow) const;
    TBool IsFieldShown(TInt aRow) const;        // its editor is visible
    void FocusEditors();
    void ActivateRowL();                        // the button or link: tells the observer

    void DrawLines(CWindowGc& aGc, const TItem& aItem) const;
    void DrawButton(CWindowGc& aGc, const TItem& aItem, TBool aHighlighted) const;
    void DrawField(CWindowGc& aGc, const TItem& aItem, TBool aHighlighted) const;
    void DrawLink(CWindowGc& aGc, const TItem& aItem, TBool aHighlighted) const;
    void DrawScrollBar(CWindowGc& aGc) const;

private:
    TForm iForm;
    TPtrC iTitle;                           // in the header bar
    RArray<TItem> iItems;                   // top to bottom
    RArray<TInt> iRows;                     // the rows' indices into iItems
    TInt iEditorCount;                      // fields made so far (component controls)
    TBool iConstructed;
    TInt iHighlighted;                      // row; -1: none
    TInt iScrollY;                          // pixels scrolled from the top of the body
    TInt iContentHeight;
    RWunderlandFont iHeadingFont;
    // touch tracking
    TInt iDragStartY;
    TInt iDragStartScroll;
    TBool iDragged;
    };

#endif // __WUNDERLANDFORMPAGE_H__
