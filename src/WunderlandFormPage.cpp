#include <aknutils.h>
#include <avkon.rsg>
#include <barsread.h>
#include <coemain.h>
#include <eikedwin.h>
#include <eikon.hrh>
#include <eikseced.h>
#include <gdi.h>
#include <gulcolor.h>
#include <txtfmlyr.h>
#include <txtfrmat.h>
#include <w32std.h>
#include "WunderlandLE_0xE4F76EAD.rsg"
#include "WunderlandFormPage.h"

using WunderlandDraw::FillRoundGradient;
using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    const TInt KMargin = 14;           // page edges to the text, button and fields
    const TInt KTopPad = 14;           // above the first item
    const TInt KHeadingGap = 12;       // between the heading and the button
    const TInt KButtonVPad = 14;       // the button's text to its top/bottom edge
    const TInt KMinButtonHeight = 50;  // a touch target
    const TInt KInfoGap = 14;          // between the button and the sign-in text
    const TInt KLabelGap = 12;         // above a field's label
    const TInt KLabelToField = 4;      // between a label and its field
    const TInt KFieldVPad = 9;         // the field's text to its top/bottom edge
    const TInt KMinFieldHeight = 44;   // a touch target
    const TInt KFieldHPad = 8;         // the field's text to its left edge
    const TInt KLinkGap = 16;          // between the last field and the link or text under it
    const TInt KLinkTapPad = 8;        // extra touch area above/below the link
    const TInt KBottomPad = 16;        // below the last item
    const TInt KCornerRadius = 4;      // the button
    // Real pixels
    const TInt KLineGap = 1;           // between wrapped lines
    const TInt KFocusFrame = 2;        // accent frame of the edited field
    const TInt KScrollBarWidth = 4;
    const TInt KMinThumbHeight = 8;
    const TInt KDragThreshold = 8;     // pixels before a tap becomes a drag

    const TInt KMaxHeadingLines = 3;
    const TInt KMaxTextLines = 6;
    const TInt KHeadingPercent = 100;  // of the primary font, bold
    const TInt KMaxDrawnText = 64;
    const TInt KItemGranularity = 6;

    // Sign in
    _LIT(KSignInTitle, "Account");
    _LIT(KSignInHeading, "Sign up for a Wunderland account to unlock more features.");
    _LIT(KCreateText, "Create a Wunderland account");
    _LIT(KSignInInfo, "If you already have a Wunderland account, please sign in.");
    _LIT(KForgotText, "Forgot your password?");
    // Sign up (the web store's register page)
    _LIT(KSignUpTitle, "Sign up");
    _LIT(KUsernameLabel, "Username");
    _LIT(KTermsText, "By registering you accept the terms of use. The privacy policy says what we keep about you.");
    _LIT(KTermsLink, "Terms of use");
    _LIT(KPrivacyLink, "Privacy policy");
    // Change password
    _LIT(KChangeTitle, "Change password");
    _LIT(KCurrentLabel, "Current password");
    _LIT(KNewLabel, "New password");
    _LIT(KConfirmLabel, "Confirm new password");
    // Sign in and sign up
    _LIT(KEmailLabel, "E-mail");
    _LIT(KPasswordLabel, "Password");
    _LIT(KSecretChar, "*");

    const TRgb KBackgroundColor()    { return WunderlandDraw::PageColor(); }
    const TRgb KHeadingColor()       { return TRgb(0x20, 0x20, 0x20); }
    const TRgb KInfoColor()          { return TRgb(0x50, 0x50, 0x50); }
    const TRgb KLabelColor()         { return TRgb(0x50, 0x50, 0x50); }
    // The button: the Categories rows' grey, dark grey when highlighted
    const TRgb KButtonTopColor()     { return KRgbWhite; }
    const TRgb KButtonBottomColor()  { return TRgb(0xF7, 0xF8, 0xF9); }   // still lighter than the page
    const TRgb KButtonBorderColor()  { return TRgb(0xC4, 0xC9, 0xCE); }
    const TRgb KButtonTextColor()    { return TRgb(0x3A, 0x3D, 0x40); }
    const TRgb KHiTopColor()         { return WunderlandDraw::MenuHighlightTop(); }
    const TRgb KHiBottomColor()      { return WunderlandDraw::MenuHighlightBottom(); }
    const TRgb KHiBorderColor()      { return TRgb(0x33, 0x36, 0x3A); }
    const TRgb KHiTextColor()        { return KRgbWhite; }
    // Fields: white with a grey border; the search field's accent frame when edited
    const TRgb KFieldColor()         { return KRgbWhite; }
    const TRgb KFieldBorderColor()   { return TRgb(0xB4, 0xB8, 0xBE); }
    const TRgb KFieldTextColor()     { return KRgbBlack; }
    const TRgb KAccentColor()        { return TRgb(0x4A, 0x97, 0xF0); }
    // The link: the store's blue; white on it when highlighted
    const TRgb KLinkColor()          { return TRgb(0x10, 0x56, 0xB4); }
    const TRgb KTrackColor()         { return TRgb(0xE8, 0xE8, 0xE8); }
    const TRgb KThumbColor()         { return TRgb(0x8A, 0x8A, 0x8A); }
    }

CWunderlandFormPage::TItem::TItem()
    : iKind(EItemText), iField(0), iHeading(EFalse), iGap(0), iBuf(NULL), iLines(NULL),
      iEdwin(NULL), iSecret(NULL), iFontSet(EFalse), iTop(0), iHeight(0), iLabelTop(0)
    {
    }

CWunderlandFormPage* CWunderlandFormPage::NewL(const CCoeControl& aParent, TForm aForm)
    {
    CWunderlandFormPage* self = new (ELeave) CWunderlandFormPage(aForm);
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandFormPage::CWunderlandFormPage(TForm aForm)
    : iForm(aForm), iItems(KItemGranularity), iRows(KItemGranularity), iHighlighted(-1)
    {
    }

void CWunderlandFormPage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    UpdateFonts();
    if (iForm == EFormSignUp)
        {
        iTitle.Set(KSignUpTitle());
        AddFieldL(EFieldUsername, KUsernameLabel, KTopPad);
        AddFieldL(EFieldEmail, KEmailLabel, KLabelGap);
        AddFieldL(EFieldPassword, KPasswordLabel, KLabelGap);
        AddTextL(KTermsText, EFalse, KLinkGap);
        // Gaps of 2 * KLinkTapPad: the links' touch areas meet, never overlap
        AddRowL(EItemLink, KTermsLink, 2 * KLinkTapPad);
        AddRowL(EItemLink, KPrivacyLink, 2 * KLinkTapPad);
        }
    else if (iForm == EFormChangePassword)
        {
        iTitle.Set(KChangeTitle());
        AddFieldL(EFieldPassword, KCurrentLabel, KTopPad);
        AddFieldL(EFieldPassword, KNewLabel, KLabelGap);
        AddFieldL(EFieldPassword, KConfirmLabel, KLabelGap);
        }
    else
        {
        iTitle.Set(KSignInTitle());
        AddTextL(KSignInHeading, ETrue, KTopPad);
        AddRowL(EItemButton, KCreateText, KHeadingGap);
        AddTextL(KSignInInfo, EFalse, KInfoGap);
        AddFieldL(EFieldEmail, KEmailLabel, KLabelGap);
        AddFieldL(EFieldPassword, KPasswordLabel, KLabelGap);
        AddRowL(EItemLink, KForgotText, KLinkGap);
        }
    iConstructed = ETrue;
    }

// The item goes into the array first; what it owns is made in place, so the
// destructor frees it whatever leaves afterwards.
void CWunderlandFormPage::AddTextL(const TDesC& aText, TBool aHeading, TInt aGap)
    {
    TItem item;
    item.iKind = EItemText;
    item.iText.Set(aText);
    item.iHeading = aHeading;
    item.iGap = aGap;
    iItems.AppendL(item);
    TItem& added = iItems[iItems.Count() - 1];
    added.iBuf = aText.AllocL();
    added.iLines = new (ELeave) CArrayFixFlat<TPtrC>(aHeading ? KMaxHeadingLines : KMaxTextLines);
    }

void CWunderlandFormPage::AddRowL(TInt aKind, const TDesC& aText, TInt aGap)
    {
    TItem item;
    item.iKind = aKind;
    item.iText.Set(aText);
    item.iGap = aGap;
    iRows.AppendL(iItems.Count());
    iItems.AppendL(item);   // on a leave iRows has an index past the end: never used, NewL fails
    }

void CWunderlandFormPage::AddFieldL(TInt aField, const TDesC& aLabel, TInt aGap)
    {
    AddRowL(EItemField, aLabel, aGap);
    TItem& item = iItems[iItems.Count() - 1];
    item.iField = aField;
    if (aField == EFieldPassword)
        {
        // The secret editor only allocates its buffers in ConstructFromResourceL()
        item.iSecret = new (ELeave) CEikSecretEditor;
        item.iSecret->SetContainerWindowL(*this);
        TResourceReader reader;
        iCoeEnv->CreateResourceReaderLC(reader, R_WUNDERLAND_PASSWORD_EDITOR);
        item.iSecret->ConstructFromResourceL(reader);
        CleanupStack::PopAndDestroy();   // the reader's buffer (no pointer to give)
        item.iSecret->SetMaxLength(KWunderlandMaxPassword);
        }
    else
        {
        item.iEdwin = new (ELeave) CEikEdwin;
        ConstructEdwinL(*item.iEdwin, aField);
        }
    ++iEditorCount;
    }

// A username or an e-mail address: lower case first, no predictive text,
// Latin letters, ASCII only (the store takes nothing else in either). The
// user can still switch case and to numbers. The e-mail
// field has the e-mail special characters (@ first) on the * key. The rest
// of the set-up needs the edwin's text view, made when it is activated: see
// ActivateL().
void CWunderlandFormPage::ConstructEdwinL(CEikEdwin& aEdwin, TInt aField)
    {
    aEdwin.SetContainerWindowL(*this);
    aEdwin.ConstructL(CEikEdwin::ENoLineOrParaBreaks | CEikEdwin::ENoAutoSelection
                      | CEikEdwin::EJustAutoCurEnd | CEikEdwin::ENoWrap
                      | CEikEdwin::EOnlyASCIIChars,
                      0, aField == EFieldEmail ? KWunderlandMaxEmail : KWunderlandMaxUsername, 1);
    aEdwin.SetAknEditorCase(EAknEditorLowerCase);
    aEdwin.SetAknEditorPermittedCaseModes(EAknEditorAllCaseModes);
    aEdwin.SetAknEditorAllowedInputModes(EAknEditorTextInputMode | EAknEditorNumericInputMode);
    aEdwin.SetAknEditorInputMode(EAknEditorTextInputMode);
    aEdwin.SetAknEditorFlags(EAknEditorFlagNoT9 | EAknEditorFlagLatinInputModesOnly);
    if (aField == EFieldEmail)
        {
        aEdwin.SetAknEditorSpecialCharacterTable(R_AVKON_EMAIL_ADDR_SPECIAL_CHARACTER_TABLE_DIALOG);
        }
    }

CWunderlandFormPage::~CWunderlandFormPage()
    {
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        TItem& item = iItems[i];
        delete item.iSecret;
        delete item.iEdwin;
        delete item.iLines;
        delete item.iBuf;
        }
    iItems.Close();
    iRows.Close();
    iHeadingFont.Close();
    }

// Activates the editors first (an edwin makes its text view then), then
// gives them our look instead of the skin's: white field, black text.
void CWunderlandFormPage::ActivateL()
    {
    CCoeControl::ActivateL();
    SetUpEditorsL();
    UpdateEditorFormatsL();
    LayoutEditors();
    }

// No skin background, so the colours below are used. The secret editor's
// font is set in SizeChanged(), as it follows the layout.
void CWunderlandFormPage::SetUpEditorsL()
    {
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        const TItem& item = iItems[i];
        if (item.iEdwin)
            {
            item.iEdwin->SetSkinBackgroundControlContextL(NULL);
            item.iEdwin->SetBackgroundColorL(KFieldColor());
            TMargins8 margins;
            margins.SetAllValuesTo(0);
            item.iEdwin->SetBorderViewMargins(margins);   // the field's padding is ours
            }
        else if (item.iSecret)
            {
            item.iSecret->SetSkinBackgroundControlContextL(NULL);
            item.iSecret->OverrideColorL(EColorControlBackground, KFieldColor());
            item.iSecret->OverrideColorL(EColorControlText, KFieldTextColor());
            }
        }
    }

// As the search bar's field: a format is only replaced when the font
// actually changed (compared by spec: Avkon layout fonts can be updated in
// place on a layout switch).
void CWunderlandFormPage::UpdateEditorFormatsL()
    {
    const TFontSpec spec(BodyFont()->FontSpecInTwips());
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        TItem& item = iItems[i];
        if (!item.iEdwin || (item.iFontSet && spec == item.iFontSpec))
            {
            continue;
            }
        TCharFormat format;
        TCharFormatMask mask;
        format.iFontSpec = spec;
        format.iFontPresentation.iTextColor = TLogicalRgb(KFieldTextColor());
        mask.SetAttrib(EAttFontTypeface);
        mask.SetAttrib(EAttFontHeight);
        mask.SetAttrib(EAttFontStrokeWeight);
        mask.SetAttrib(EAttColor);
        CCharFormatLayer* layer = CCharFormatLayer::NewL(format, mask);
        // Assumed to take ownership (see CWunderlandSearchBar::UpdateEditorFontL)
        item.iEdwin->SetCharFormatLayer(layer);
        item.iFontSpec = spec;
        item.iFontSet = ETrue;
        item.iEdwin->NotifyNewFormatL();   // re-lay out the text in the new font
        }
    }

void CWunderlandFormPage::Reset()
    {
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        if (iItems[i].iSecret)
            {
            iItems[i].iSecret->Reset();
            }
        }
    SetHighlighted(-1);
    SetScroll(0);
    LayoutEditors();
    DrawDeferred();
    }

void CWunderlandFormPage::ClearField(TInt aRow)
    {
    if (aRow < 0 || aRow >= Count())
        {
        return;
        }
    CEikSecretEditor* secret = RowItem(aRow).iSecret;
    if (secret)
        {
        secret->Reset();
        DrawDeferred();   // the page draws the stars of a hidden editor
        }
    }

void CWunderlandFormPage::GetFieldText(TInt aRow, TDes& aText) const
    {
    aText.Zero();
    if (aRow < 0 || aRow >= Count())
        {
        return;
        }
    const TItem& item = RowItem(aRow);
    if (item.iEdwin)
        {
        // The edwins' own limits (KWunderlandMaxEmail, ...) fit the callers' buffers
        if (item.iEdwin->TextLength() <= aText.MaxLength())
            {
            item.iEdwin->GetText(aText);
            }
        }
    else if (item.iSecret)
        {
        aText.Copy(item.iSecret->Buffer().Left(aText.MaxLength()));
        }
    }

void CWunderlandFormPage::SetFieldTextL(TInt aRow, const TDesC& aText)
    {
    if (aRow < 0 || aRow >= Count())
        {
        return;
        }
    CEikEdwin* edwin = RowItem(aRow).iEdwin;
    if (!edwin)
        {
        return;
        }
    TPtrC text(aText.Left(edwin->MaxLength()));
    edwin->SetTextL(&text);
    edwin->SetCursorPosL(text.Length(), EFalse);
    DrawDeferred();
    }

TInt CWunderlandFormPage::Count() const
    {
    return iRows.Count();
    }

TInt CWunderlandFormPage::Highlighted() const
    {
    return iHighlighted;
    }

void CWunderlandFormPage::SetHighlighted(TInt aIndex)
    {
    if (aIndex < -1 || aIndex >= Count())
        {
        aIndex = -1;
        }
    if (aIndex != iHighlighted)
        {
        iHighlighted = aIndex;
        DrawDeferred();
        }
    if (aIndex >= 0)
        {
        EnsureVisible(aIndex);
        }
    LayoutEditors();   // focuses the field's editor, or none
    }

TBool CWunderlandFormPage::MoveHighlight(TInt aDelta)
    {
    const TInt target = iHighlighted + aDelta;
    if (iHighlighted < 0 || target < 0 || target >= Count())
        {
        return EFalse;
        }
    SetHighlighted(target);
    return ETrue;
    }

// The editors follow the page: a hidden page has none shown, so none draws
// or takes input. LayoutEditors() shows them again.
void CWunderlandFormPage::MakeVisible(TBool aVisible)
    {
    CCoeControl::MakeVisible(aVisible);
    LayoutEditors();
    }

// ---------------------------------------------------------------------------
// Geometry

const CFont* CWunderlandFormPage::BodyFont() const
    {
    return AknLayoutUtils::FontFromId(EAknLogicalFontSecondaryFont);
    }

const CFont* CWunderlandFormPage::ButtonFont() const
    {
    return AknLayoutUtils::FontFromId(EAknLogicalFontPrimarySmallFont);   // small bold
    }

void CWunderlandFormPage::UpdateFonts()
    {
    iHeadingFont.Update(EAknLogicalFontPrimaryFont, KHeadingPercent, ETrue);
    }

TRect CWunderlandFormPage::HeaderRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TSize(rect.Width(), WunderlandDraw::PageHeaderHeight()));
    }

TRect CWunderlandFormPage::BodyRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl.iX, HeaderRect().iBr.iY, rect.iBr.iX, rect.iBr.iY);
    }

TInt CWunderlandFormPage::TextWidth() const
    {
    return Rect().Width() - 2 * Px(KMargin);
    }

TInt CWunderlandFormPage::HeadingLineHeight() const
    {
    return iHeadingFont.Font()->HeightInPixels() + KLineGap;
    }

TInt CWunderlandFormPage::BodyLineHeight() const
    {
    return BodyFont()->HeightInPixels() + KLineGap;
    }

TInt CWunderlandFormPage::ButtonHeight() const
    {
    const TInt h = ButtonFont()->HeightInPixels() + 2 * Px(KButtonVPad);
    return h > Px(KMinButtonHeight) ? h : Px(KMinButtonHeight);
    }

TInt CWunderlandFormPage::FieldHeight() const
    {
    const TInt h = BodyFont()->HeightInPixels() + 2 * Px(KFieldVPad);
    return h > Px(KMinFieldHeight) ? h : Px(KMinFieldHeight);
    }

// Top to bottom, each item's gap above it; a field is its label, then the box.
void CWunderlandFormPage::LayOutItems()
    {
    TInt y = 0;
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        TItem& item = iItems[i];
        y += Px(item.iGap);
        item.iTop = y;
        switch (item.iKind)
            {
            case EItemText:
                item.iHeight = item.iLines->Count()
                    * (item.iHeading ? HeadingLineHeight() : BodyLineHeight());
                break;
            case EItemButton:
                item.iHeight = ButtonHeight();
                break;
            case EItemField:
                item.iLabelTop = y;
                item.iTop = y + BodyLineHeight() + Px(KLabelToField);
                item.iHeight = FieldHeight();
                break;
            default:   // the link
                item.iHeight = BodyLineHeight();
                break;
            }
        y = item.iTop + item.iHeight;
        }
    iContentHeight = y + Px(KBottomPad);
    }

const CWunderlandFormPage::TItem& CWunderlandFormPage::RowItem(TInt aRow) const
    {
    return iItems[iRows[aRow]];
    }

TRect CWunderlandFormPage::ItemRect(const TItem& aItem) const
    {
    const TRect body(BodyRect());
    const TInt top = body.iTl.iY - iScrollY + aItem.iTop;
    return TRect(body.iTl.iX + Px(KMargin), top, body.iBr.iX - Px(KMargin), top + aItem.iHeight);
    }

TRect CWunderlandFormPage::LinkRect(const TItem& aItem) const
    {
    TRect rect(ItemRect(aItem));
    TInt w = BodyFont()->TextWidthInPixels(aItem.iText);
    if (w > rect.Width())
        {
        w = rect.Width();
        }
    rect.iBr.iX = rect.iTl.iX + w;
    return rect;
    }

// Inside the field's padding and focus frame, one text line high, centred.
TRect CWunderlandFormPage::EditorRect(const TRect& aField) const
    {
    const CFont* font = BodyFont();
    const TInt left = aField.iTl.iX + Px(KFieldHPad);
    const TInt right = aField.iBr.iX - KFocusFrame - 1;
    TInt h = font->HeightInPixels() + font->DescentInPixels();
    const TInt maxH = aField.Height() - 2 * KFocusFrame;
    if (h > maxH)
        {
        h = maxH;
        }
    if (right <= left || h <= 0)
        {
        return TRect(aField.Center(), TSize(0, 0));
        }
    const TInt top = aField.iTl.iY + (aField.Height() - h) / 2;
    return TRect(left, top, right, top + h);
    }

TInt CWunderlandFormPage::RowAt(const TPoint& aPos) const
    {
    if (!BodyRect().Contains(aPos))
        {
        return -1;
        }
    const TInt count = Count();
    for (TInt row = 0; row < count; ++row)
        {
        const TItem& item = RowItem(row);
        TRect rect(item.iKind == EItemLink ? LinkRect(item) : ItemRect(item));
        if (item.iKind == EItemLink)
            {
            rect.Grow(0, Px(KLinkTapPad));
            }
        if (rect.Contains(aPos))
            {
            return row;
            }
        }
    return -1;
    }

void CWunderlandFormPage::SetScroll(TInt aScrollY)
    {
    TInt maxScroll = iContentHeight - BodyRect().Height();
    if (maxScroll < 0)
        {
        maxScroll = 0;
        }
    if (aScrollY > maxScroll)
        {
        aScrollY = maxScroll;
        }
    if (aScrollY < 0)
        {
        aScrollY = 0;
        }
    if (aScrollY != iScrollY)
        {
        iScrollY = aScrollY;
        LayoutEditors();
        DrawDeferred();
        }
    }

// A field brings its label along; the first row everything above it, the
// last row everything below it (the link's margin, the terms under the
// password).
void CWunderlandFormPage::EnsureVisible(TInt aRow)
    {
    const TItem& item = RowItem(aRow);
    TInt top = (item.iKind == EItemField) ? item.iLabelTop : item.iTop;
    TInt bottom = item.iTop + item.iHeight;
    if (aRow == 0)
        {
        top = 0;
        }
    if (aRow == Count() - 1)
        {
        bottom = iContentHeight;
        }
    const TInt view = BodyRect().Height();
    if (bottom - top > view)
        {
        bottom = top + view;   // the top wins
        }
    if (top < iScrollY)
        {
        SetScroll(top);
        }
    else if (bottom > iScrollY + view)
        {
        SetScroll(bottom - view);
        }
    }

CCoeControl* CWunderlandFormPage::Editor(const TItem& aItem) const
    {
    if (aItem.iEdwin)
        {
        return aItem.iEdwin;
        }
    return aItem.iSecret;   // NULL if not a field
    }

CCoeControl* CWunderlandFormPage::RowEditor(TInt aRow) const
    {
    return (aRow >= 0 && aRow < Count()) ? Editor(RowItem(aRow)) : NULL;
    }

TBool CWunderlandFormPage::IsRowField(TInt aRow) const
    {
    return RowEditor(aRow) != NULL;
    }

TBool CWunderlandFormPage::IsFieldShown(TInt aRow) const
    {
    const CCoeControl* editor = RowEditor(aRow);
    return editor && editor->IsVisible();
    }

// An editor is only shown while the page is and its whole field is below
// the header; the page draws the field's text otherwise (DrawField).
void CWunderlandFormPage::LayoutEditors()
    {
    if (!iConstructed)
        {
        return;
        }
    const TRect body(BodyRect());
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        CCoeControl* editor = Editor(iItems[i]);
        if (!editor)
            {
            continue;
            }
        const TRect field(ItemRect(iItems[i]));
        editor->SetRect(EditorRect(field));
        const TBool shown = IsVisible() && field.iTl.iY >= body.iTl.iY && field.iBr.iY <= body.iBr.iY;
        if (shown != editor->IsVisible())
            {
            editor->MakeVisible(shown);
            DrawDeferred();   // the page's copy of the text goes or comes back
            }
        }
    FocusEditors();
    }

// The highlighted field's editor, if shown, has the focus (cursor, input);
// the others lose it first, so only one is ever focused. No EDrawNow: the
// editors draw straight into the shared window; DrawDeferred() repaints.
void CWunderlandFormPage::FocusEditors()
    {
    CCoeControl* wanted = RowEditor(iHighlighted);
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        CCoeControl* editor = Editor(iItems[i]);
        if (editor && editor != wanted && editor->IsFocused())
            {
            editor->SetFocus(EFalse);
            DrawDeferred();
            }
        }
    const TBool focus = wanted && wanted->IsVisible() && IsActivated();
    if (focus && !wanted->IsFocused())
        {
        wanted->SetFocus(ETrue);
        DrawDeferred();
        }
    else if (!focus && wanted && wanted->IsFocused())
        {
        wanted->SetFocus(EFalse);
        DrawDeferred();
        }
    }

void CWunderlandFormPage::WrapTextL()
    {
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        TItem& item = iItems[i];
        if (item.iKind != EItemText)
            {
            continue;
            }
        const CFont* font = item.iHeading ? iHeadingFont.Font() : BodyFont();
        WrapL(*item.iBuf, item.iText, *font, *item.iLines);
        const TInt maxLines = item.iHeading ? KMaxHeadingLines : KMaxTextLines;
        if (item.iLines->Count() > maxLines)
            {
            item.iLines->Delete(maxLines, item.iLines->Count() - maxLines);
            }
        }
    }

// WrapToArrayL() writes into the text it wraps (a _LIT panics KERN-EXEC 3),
// so it gets aBuf, a heap copy of aText refreshed each time. The lines
// point into aBuf.
void CWunderlandFormPage::WrapL(HBufC& aBuf, const TDesC& aText, const CFont& aFont,
                                CArrayFixFlat<TPtrC>& aLines)
    {
    aLines.Reset();
    const TInt width = TextWidth();
    if (width <= 0)
        {
        return;
        }
    TPtr text(aBuf.Des());
    text.Copy(aText);
    AknTextUtils::WrapToArrayL(text, width, aFont, aLines);
    }

// The fonts follow the layout, which always comes with a SetRect(). If
// wrapping fails, the texts are simply not shown.
void CWunderlandFormPage::SizeChanged()
    {
    if (!iConstructed)
        {
        return;
        }
    UpdateFonts();
    TRAPD(err, WrapTextL());
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        const TItem& item = iItems[i];
        if (err != KErrNone && item.iLines)
            {
            item.iLines->Reset();
            }
        if (item.iSecret)
            {
            item.iSecret->AknSetFont(*BodyFont());
            }
        }
    LayOutItems();
    if (IsActivated())   // before that the edwins have no text view; ActivateL() does it
        {
        TRAP_IGNORE(UpdateEditorFormatsL());   // only leaves on OOM; the old font stays
        }
    SetScroll(iScrollY);   // re-clamp
    if (iHighlighted >= 0)
        {
        EnsureVisible(iHighlighted);
        }
    LayoutEditors();
    }

TInt CWunderlandFormPage::CountComponentControls() const
    {
    return iEditorCount;
    }

// The editors, top to bottom
CCoeControl* CWunderlandFormPage::ComponentControl(TInt aIndex) const
    {
    const TInt count = iItems.Count();
    for (TInt i = 0; i < count; ++i)
        {
        CCoeControl* editor = Editor(iItems[i]);
        if (editor && aIndex-- == 0)
            {
            return editor;
            }
        }
    return NULL;
    }

// ---------------------------------------------------------------------------
// Input

void CWunderlandFormPage::ActivateRowL()
    {
    ReportEventL(MCoeControlObserver::EEventStateChanged);
    }

// Up/Down move through the rows (into the first one when none is
// highlighted). OK in a field goes on to the next field; on the button or
// the link it tells the observer. A field being edited gets every other key
// (Left/Right move its cursor).
TKeyResponse CWunderlandFormPage::OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType)
    {
    if (aType == EEventKey)
        {
        switch (aKeyEvent.iCode)
            {
            case EKeyUpArrow:
            case EKeyDownArrow:
                if (iHighlighted < 0)
                    {
                    SetHighlighted(0);
                    }
                else
                    {
                    MoveHighlight(aKeyEvent.iCode == EKeyDownArrow ? 1 : -1);   // no wrapping
                    }
                return EKeyWasConsumed;
            case EKeyOK:
            case EKeyEnter:
                if (IsRowField(iHighlighted))
                    {
                    if (IsRowField(iHighlighted + 1))
                        {
                        SetHighlighted(iHighlighted + 1);
                        }
                    }
                else if (iHighlighted >= 0)
                    {
                    ActivateRowL();
                    }
                return EKeyWasConsumed;
            default:
                break;
            }
        }
    CCoeControl* editor = RowEditor(iHighlighted);
    if (!editor)
        {
        // Left/Right have nothing to do here; the softkeys aren't ours
        const TBool arrow = (aKeyEvent.iCode == EKeyLeftArrow || aKeyEvent.iCode == EKeyRightArrow);
        return aType == EEventKey && arrow ? EKeyWasConsumed : EKeyWasNotConsumed;
        }
    if (!editor->IsVisible())
        {
        EnsureVisible(iHighlighted);   // typing into a field scrolled out of view
        LayoutEditors();
        }
    return editor->OfferKeyEventL(aKeyEvent, aType);
    }

// Only delivered on touch devices (S60 5th Edition). A finger down on a
// field edits it and goes on to its editor (cursor, virtual keyboard).
// Dragging scrolls; a tap without a drag on the button or the link
// highlights it and tells the observer.
void CWunderlandFormPage::HandlePointerEventL(const TPointerEvent& aPointerEvent)
    {
    const TPoint pos(aPointerEvent.iPosition);
    switch (aPointerEvent.iType)
        {
        case TPointerEvent::EButton1Down:
            {
            iDragStartY = pos.iY;
            iDragStartScroll = iScrollY;
            iDragged = EFalse;
            const TInt row = RowAt(pos);
            if (IsRowField(row))
                {
                SetHighlighted(row);   // shows and focuses the editor, so it gets this tap too
                }
            break;
            }
        case TPointerEvent::EDrag:
            {
            const TInt dy = iDragStartY - pos.iY;
            if (!iDragged && Abs(dy) >= KDragThreshold)
                {
                iDragged = ETrue;
                }
            if (iDragged)
                {
                SetScroll(iDragStartScroll + dy);
                if (IsRowField(iHighlighted) && !IsFieldShown(iHighlighted))
                    {
                    SetHighlighted(-1);   // the edited field left the view
                    }
                return;   // not to the editor: no text selection while scrolling
                }
            break;
            }
        case TPointerEvent::EButton1Up:
            {
            const TBool tapped = !iDragged;
            iDragged = EFalse;
            if (tapped)
                {
                const TInt row = RowAt(pos);
                if (row >= 0 && !IsRowField(row))
                    {
                    SetHighlighted(row);
                    ActivateRowL();   // the observer may hide this page: nothing more here
                    return;
                    }
                }
            break;
            }
        default:
            break;
        }
    CCoeControl::HandlePointerEventL(aPointerEvent);   // to the editors
    }

// ---------------------------------------------------------------------------
// Drawing

void CWunderlandFormPage::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    const TRect body(BodyRect());
    gc.SetClippingRect(body);
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KBackgroundColor());
    gc.DrawRect(body);

    const TInt count = iItems.Count();
    TInt row = 0;
    for (TInt i = 0; i < count; ++i)
        {
        const TItem& item = iItems[i];
        if (item.iKind == EItemText)
            {
            DrawLines(gc, item);
            continue;
            }
        const TBool highlighted = (row == iHighlighted);
        ++row;
        switch (item.iKind)
            {
            case EItemButton:
                DrawButton(gc, item, highlighted);
                break;
            case EItemField:
                DrawField(gc, item, highlighted);
                break;
            default:
                DrawLink(gc, item, highlighted);
                break;
            }
        }

    if (iContentHeight > body.Height())
        {
        DrawScrollBar(gc);
        }
    gc.CancelClippingRect();

    WunderlandDraw::DrawPageHeader(gc, HeaderRect(), iTitle);
    }

void CWunderlandFormPage::DrawLines(CWindowGc& aGc, const TItem& aItem) const
    {
    const CFont& font = aItem.iHeading ? *iHeadingFont.Font() : *BodyFont();
    const TInt lineHeight = aItem.iHeading ? HeadingLineHeight() : BodyLineHeight();
    const TRect rect(ItemRect(aItem));
    aGc.UseFont(&font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(aItem.iHeading ? KHeadingColor() : KInfoColor());
    TInt top = rect.iTl.iY;
    const TInt count = aItem.iLines->Count();
    for (TInt i = 0; i < count; ++i)
        {
        aGc.DrawText((*aItem.iLines)[i], TPoint(rect.iTl.iX, top + font.AscentInPixels()));
        top += lineHeight;
        }
    aGc.DiscardFont();
    }

// A Categories row with the text centred: 1px border, gradient inside.
void CWunderlandFormPage::DrawButton(CWindowGc& aGc, const TItem& aItem, TBool aHighlighted) const
    {
    const TRect button(ItemRect(aItem));
    const TRgb border(aHighlighted ? KHiBorderColor() : KButtonBorderColor());
    FillRoundGradient(aGc, button, border, border, KCornerRadius);
    TRect inner(button);
    inner.Shrink(1, 1);
    FillRoundGradient(aGc, inner,
                      aHighlighted ? KHiTopColor() : KButtonTopColor(),
                      aHighlighted ? KHiBottomColor() : KButtonBottomColor(),
                      KCornerRadius - 1);

    const CFont* font = ButtonFont();
    TBuf<KMaxDrawnText> text(aItem.iText.Left(KMaxDrawnText));
    AknTextUtils::ClipToFit(text, *font, button.Width() - 2 * Px(KMargin));
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(aHighlighted ? KHiTextColor() : KButtonTextColor());
    const TInt baseline = (button.Height() + font->AscentInPixels() - font->DescentInPixels()) / 2;
    aGc.DrawText(text, button, baseline, CGraphicsContext::ECenter);
    aGc.DiscardFont();
    }

// The label, then the box: grey border, or the accent frame while edited.
// The editor draws the text while it is shown; otherwise it is drawn here.
void CWunderlandFormPage::DrawField(CWindowGc& aGc, const TItem& aItem, TBool aHighlighted) const
    {
    const CFont* font = BodyFont();
    const TRect field(ItemRect(aItem));
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KLabelColor());
    aGc.DrawText(aItem.iText, TPoint(field.iTl.iX,
                                     BodyRect().iTl.iY - iScrollY + aItem.iLabelTop + font->AscentInPixels()));
    aGc.DiscardFont();

    aGc.SetPenStyle(CGraphicsContext::ENullPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(aHighlighted ? KAccentColor() : KFieldBorderColor());
    aGc.DrawRect(field);
    TRect inner(field);
    const TInt frame = aHighlighted ? KFocusFrame : 1;
    inner.Shrink(frame, frame);
    aGc.SetBrushColor(KFieldColor());
    aGc.DrawRect(inner);

    const CCoeControl* editor = Editor(aItem);
    if (editor && editor->IsVisible())
        {
        return;
        }
    TBuf<KWunderlandMaxEmail> text;
    if (aItem.iEdwin)
        {
        if (aItem.iEdwin->TextLength() <= text.MaxLength())
            {
            aItem.iEdwin->GetText(text);
            }
        }
    else if (aItem.iSecret)
        {
        const TInt count = aItem.iSecret->Buffer().Length();
        for (TInt i = 0; i < count && text.Length() < text.MaxLength(); ++i)
            {
            text.Append(KSecretChar);
            }
        }
    const TRect editorRect(EditorRect(field));
    AknTextUtils::ClipToFit(text, *font, editorRect.Width());
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KFieldTextColor());
    aGc.DrawText(text, TPoint(editorRect.iTl.iX, editorRect.iTl.iY + font->AscentInPixels()));
    aGc.DiscardFont();
    }

// Underlined in the store's blue; white on blue when highlighted.
void CWunderlandFormPage::DrawLink(CWindowGc& aGc, const TItem& aItem, TBool aHighlighted) const
    {
    const TRect link(LinkRect(aItem));
    if (aHighlighted)
        {
        TRect back(link);
        back.Grow(Px(4), Px(2));
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(KLinkColor());
        aGc.DrawRect(back);
        }
    const CFont* font = BodyFont();
    TBuf<KMaxDrawnText> text(aItem.iText.Left(KMaxDrawnText));
    AknTextUtils::ClipToFit(text, *font, ItemRect(aItem).Width());
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(aHighlighted ? KRgbWhite : KLinkColor());
    aGc.SetUnderlineStyle(EUnderlineOn);
    aGc.DrawText(text, TPoint(link.iTl.iX, link.iTl.iY + font->AscentInPixels()));
    aGc.SetUnderlineStyle(EUnderlineOff);
    aGc.DiscardFont();
    }

void CWunderlandFormPage::DrawScrollBar(CWindowGc& aGc) const
    {
    const TRect body(BodyRect());
    const TRect track(body.iBr.iX - KScrollBarWidth, body.iTl.iY, body.iBr.iX, body.iBr.iY);
    const TInt content = iContentHeight;
    const TInt view = body.Height();
    TInt thumbH = track.Height() * view / content;
    if (thumbH < KMinThumbHeight)
        {
        thumbH = KMinThumbHeight;
        }
    const TInt maxScroll = content - view;
    const TInt thumbY = track.iTl.iY + (track.Height() - thumbH) * iScrollY / (maxScroll > 0 ? maxScroll : 1);
    aGc.SetPenStyle(CGraphicsContext::ENullPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(KTrackColor());
    aGc.DrawRect(track);
    aGc.SetBrushColor(KThumbColor());
    aGc.DrawRect(TRect(track.iTl.iX + 1, thumbY, track.iBr.iX - 1, thumbY + thumbH));
    }
