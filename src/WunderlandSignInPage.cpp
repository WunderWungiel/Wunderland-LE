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
#include "WunderlandSignInPage.h"

using WunderlandDraw::FillRoundGradient;
using WunderlandDraw::Px;

namespace
    {
    // Pixel sizes for a 360 px short screen side; used through Px().
    const TInt KMargin = 14;           // page edges to the text, button and fields
    const TInt KTopPad = 14;           // above the heading
    const TInt KHeadingGap = 12;       // between the heading and the button
    const TInt KButtonVPad = 14;       // the button's text to its top/bottom edge
    const TInt KMinButtonHeight = 50;  // a touch target
    const TInt KInfoGap = 14;          // between the button and the sign-in text
    const TInt KLabelGap = 12;         // above a field's label
    const TInt KLabelToField = 4;      // between a label and its field
    const TInt KFieldVPad = 9;         // the field's text to its top/bottom edge
    const TInt KMinFieldHeight = 44;   // a touch target
    const TInt KFieldHPad = 8;         // the field's text to its left edge
    const TInt KLinkGap = 16;          // between the password field and the link
    const TInt KLinkTapPad = 8;        // extra touch area above/below the link
    const TInt KBottomPad = 16;        // below the link
    const TInt KCornerRadius = 4;      // the button
    // Real pixels
    const TInt KLineGap = 1;           // between wrapped lines
    const TInt KFocusFrame = 2;        // accent frame of the edited field
    const TInt KScrollBarWidth = 4;
    const TInt KMinThumbHeight = 8;
    const TInt KDragThreshold = 8;     // pixels before a tap becomes a drag

    const TInt KMaxHeadingLines = 3;
    const TInt KMaxInfoLines = 4;
    const TInt KHeadingPercent = 100;  // of the primary font, bold
    const TInt KMaxDrawnText = 64;

    _LIT(KTitle, "Account");
    _LIT(KHeading, "Sign up for a Wunderland account to unlock more features.");
    _LIT(KCreateText, "Create a Wunderland account");
    _LIT(KInfo, "If you already have a Wunderland account, please sign in.");
    _LIT(KEmailLabel, "E-mail");
    _LIT(KPasswordLabel, "Password");
    _LIT(KForgotText, "Forgot your password?");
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
    const TRgb KHiTopColor()         { return TRgb(0x6C, 0x71, 0x78); }
    const TRgb KHiBottomColor()      { return TRgb(0x3E, 0x42, 0x48); }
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

CWunderlandSignInPage* CWunderlandSignInPage::NewL(const CCoeControl& aParent)
    {
    CWunderlandSignInPage* self = new (ELeave) CWunderlandSignInPage;
    CleanupStack::PushL(self);
    self->ConstructL(aParent);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandSignInPage::CWunderlandSignInPage()
    : iHighlighted(-1)
    {
    }

void CWunderlandSignInPage::ConstructL(const CCoeControl& aParent)
    {
    SetContainerWindowL(aParent);
    iHeading = KHeading().AllocL();
    iHeadingLines = new (ELeave) CArrayFixFlat<TPtrC>(KMaxHeadingLines);
    iInfo = KInfo().AllocL();
    iInfoLines = new (ELeave) CArrayFixFlat<TPtrC>(KMaxInfoLines);
    UpdateFonts();

    iEmail = new (ELeave) CEikEdwin;
    iEmail->SetContainerWindowL(*this);
    iEmail->ConstructL(CEikEdwin::ENoLineOrParaBreaks | CEikEdwin::ENoAutoSelection
                       | CEikEdwin::EJustAutoCurEnd | CEikEdwin::ENoWrap,
                       0, KWunderlandMaxEmail, 1);
    // An e-mail address: lower case, no predictive text, the e-mail special
    // characters (@ first) on the * key. The user can still switch case and
    // to numbers.
    iEmail->SetAknEditorCase(EAknEditorLowerCase);
    iEmail->SetAknEditorPermittedCaseModes(EAknEditorAllCaseModes);
    iEmail->SetAknEditorAllowedInputModes(EAknEditorTextInputMode | EAknEditorNumericInputMode);
    iEmail->SetAknEditorInputMode(EAknEditorTextInputMode);
    iEmail->SetAknEditorFlags(EAknEditorFlagNoT9 | EAknEditorFlagLatinInputModesOnly);
    iEmail->SetAknEditorSpecialCharacterTable(R_AVKON_EMAIL_ADDR_SPECIAL_CHARACTER_TABLE_DIALOG);
    // The rest of its setup needs its text view, made when it is activated:
    // see ActivateL().

    // The secret editor only allocates its buffers in ConstructFromResourceL()
    iPassword = new (ELeave) CEikSecretEditor;
    iPassword->SetContainerWindowL(*this);
    TResourceReader reader;
    iCoeEnv->CreateResourceReaderLC(reader, R_WUNDERLAND_PASSWORD_EDITOR);
    iPassword->ConstructFromResourceL(reader);
    CleanupStack::PopAndDestroy();   // the reader's buffer (no pointer to give)
    iPassword->SetMaxLength(KWunderlandMaxPassword);
    }

CWunderlandSignInPage::~CWunderlandSignInPage()
    {
    delete iPassword;
    delete iEmail;
    delete iInfoLines;
    delete iInfo;
    delete iHeadingLines;
    delete iHeading;
    iHeadingFont.Close();
    }

// Activates the editors first (the edwin makes its text view then), then
// gives them our look instead of the skin's: white field, black text.
void CWunderlandSignInPage::ActivateL()
    {
    CCoeControl::ActivateL();
    iEmail->SetSkinBackgroundControlContextL(NULL);
    iEmail->SetBackgroundColorL(KFieldColor());
    TMargins8 margins;
    margins.SetAllValuesTo(0);
    iEmail->SetBorderViewMargins(margins);   // the field's padding is ours
    UpdateEditorFormatL();
    SetUpSecretEditorL();
    LayoutEditors();
    }

// As the search bar's field: the format is only replaced when the font
// actually changed (compared by spec: Avkon layout fonts can be updated in
// place on a layout switch).
void CWunderlandSignInPage::UpdateEditorFormatL()
    {
    const TFontSpec spec(BodyFont()->FontSpecInTwips());
    if (iEmailFontSet && spec == iEmailFontSpec)
        {
        return;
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
    iEmail->SetCharFormatLayer(layer);
    iEmailFontSpec = spec;
    iEmailFontSet = ETrue;
    iEmail->NotifyNewFormatL();   // re-lay out the text in the new font
    }

// No skin background, so the colours below are used. The font is set in
// SizeChanged(), as it follows the layout.
void CWunderlandSignInPage::SetUpSecretEditorL()
    {
    iPassword->SetSkinBackgroundControlContextL(NULL);
    iPassword->OverrideColorL(EColorControlBackground, KFieldColor());
    iPassword->OverrideColorL(EColorControlText, KFieldTextColor());
    }

void CWunderlandSignInPage::Reset()
    {
    iPassword->Reset();
    SetHighlighted(-1);
    SetScroll(0);
    LayoutEditors();
    DrawDeferred();
    }

TInt CWunderlandSignInPage::Count() const
    {
    return ERowCount;
    }

TInt CWunderlandSignInPage::Highlighted() const
    {
    return iHighlighted;
    }

void CWunderlandSignInPage::SetHighlighted(TInt aIndex)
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

TBool CWunderlandSignInPage::MoveHighlight(TInt aDelta)
    {
    const TInt target = iHighlighted + aDelta;
    if (iHighlighted < 0 || target < 0 || target >= Count())
        {
        return EFalse;
        }
    SetHighlighted(target);
    return ETrue;
    }

// ---------------------------------------------------------------------------
// Geometry

const CFont* CWunderlandSignInPage::BodyFont() const
    {
    return AknLayoutUtils::FontFromId(EAknLogicalFontSecondaryFont);
    }

const CFont* CWunderlandSignInPage::ButtonFont() const
    {
    return AknLayoutUtils::FontFromId(EAknLogicalFontPrimarySmallFont);   // small bold
    }

void CWunderlandSignInPage::UpdateFonts()
    {
    iHeadingFont.Update(EAknLogicalFontPrimaryFont, KHeadingPercent, ETrue);
    }

TRect CWunderlandSignInPage::HeaderRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TSize(rect.Width(), WunderlandDraw::PageHeaderHeight()));
    }

TRect CWunderlandSignInPage::BodyRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl.iX, HeaderRect().iBr.iY, rect.iBr.iX, rect.iBr.iY);
    }

TInt CWunderlandSignInPage::TextWidth() const
    {
    return Rect().Width() - 2 * Px(KMargin);
    }

TInt CWunderlandSignInPage::HeadingLineHeight() const
    {
    return iHeadingFont.Font()->HeightInPixels() + KLineGap;
    }

TInt CWunderlandSignInPage::BodyLineHeight() const
    {
    return BodyFont()->HeightInPixels() + KLineGap;
    }

TInt CWunderlandSignInPage::ButtonHeight() const
    {
    const TInt h = ButtonFont()->HeightInPixels() + 2 * Px(KButtonVPad);
    return h > Px(KMinButtonHeight) ? h : Px(KMinButtonHeight);
    }

TInt CWunderlandSignInPage::FieldHeight() const
    {
    const TInt h = BodyFont()->HeightInPixels() + 2 * Px(KFieldVPad);
    return h > Px(KMinFieldHeight) ? h : Px(KMinFieldHeight);
    }

// Heading, button, sign-in text, then label + field twice, then the link.
TInt CWunderlandSignInPage::LabelTop(TInt aRow) const
    {
    if (aRow == ERowPassword)
        {
        return RowTop(ERowEmail) + FieldHeight() + Px(KLabelGap);
        }
    // E-mail: under the sign-in text
    return RowTop(ERowCreate) + ButtonHeight() + Px(KInfoGap)
        + iInfoLines->Count() * BodyLineHeight() + Px(KLabelGap);
    }

TInt CWunderlandSignInPage::RowTop(TInt aRow) const
    {
    switch (aRow)
        {
        case ERowCreate:
            return Px(KTopPad) + iHeadingLines->Count() * HeadingLineHeight() + Px(KHeadingGap);
        case ERowEmail:
        case ERowPassword:
            return LabelTop(aRow) + BodyLineHeight() + Px(KLabelToField);
        default:   // the link
            return RowTop(ERowPassword) + FieldHeight() + Px(KLinkGap);
        }
    }

TInt CWunderlandSignInPage::RowHeight(TInt aRow) const
    {
    switch (aRow)
        {
        case ERowCreate:
            return ButtonHeight();
        case ERowEmail:
        case ERowPassword:
            return FieldHeight();
        default:
            return BodyLineHeight();
        }
    }

TInt CWunderlandSignInPage::ContentHeight() const
    {
    return RowTop(ERowForgot) + RowHeight(ERowForgot) + Px(KBottomPad);
    }

TRect CWunderlandSignInPage::RowRect(TInt aRow) const
    {
    const TRect body(BodyRect());
    const TInt top = body.iTl.iY - iScrollY + RowTop(aRow);
    return TRect(body.iTl.iX + Px(KMargin), top, body.iBr.iX - Px(KMargin), top + RowHeight(aRow));
    }

TRect CWunderlandSignInPage::LinkRect() const
    {
    TRect rect(RowRect(ERowForgot));
    TInt w = BodyFont()->TextWidthInPixels(KForgotText);
    if (w > rect.Width())
        {
        w = rect.Width();
        }
    rect.iBr.iX = rect.iTl.iX + w;
    return rect;
    }

// Inside the field's padding and focus frame, one text line high, centred.
TRect CWunderlandSignInPage::EditorRect(const TRect& aField) const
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

TInt CWunderlandSignInPage::RowAt(const TPoint& aPos) const
    {
    if (!BodyRect().Contains(aPos))
        {
        return -1;
        }
    for (TInt row = 0; row < ERowCount; ++row)
        {
        TRect rect(row == ERowForgot ? LinkRect() : RowRect(row));
        if (row == ERowForgot)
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

void CWunderlandSignInPage::SetScroll(TInt aScrollY)
    {
    TInt maxScroll = ContentHeight() - BodyRect().Height();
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

// A field brings its label along; the button the heading above it, the
// link the bottom margin.
void CWunderlandSignInPage::EnsureVisible(TInt aRow)
    {
    TInt top = RowTop(aRow);
    TInt bottom = top + RowHeight(aRow);
    if (aRow == ERowCreate)
        {
        top = 0;
        }
    else if (aRow == ERowEmail || aRow == ERowPassword)
        {
        top = LabelTop(aRow);
        }
    else
        {
        bottom = ContentHeight();
        }
    const TInt view = BodyRect().Height();
    if (top < iScrollY)
        {
        SetScroll(top);
        }
    else if (bottom > iScrollY + view)
        {
        SetScroll(bottom - view);
        }
    }

CCoeControl* CWunderlandSignInPage::Editor(TInt aRow) const
    {
    switch (aRow)
        {
        case ERowEmail:
            return iEmail;
        case ERowPassword:
            return iPassword;
        default:
            return NULL;
        }
    }

TBool CWunderlandSignInPage::IsFieldShown(TInt aRow) const
    {
    const CCoeControl* editor = Editor(aRow);
    return editor && editor->IsVisible();
    }

// An editor is only shown while its whole field is below the header; the
// page draws the field's text otherwise (DrawField).
void CWunderlandSignInPage::LayoutEditors()
    {
    if (!iEmail || !iPassword)
        {
        return;
        }
    const TRect body(BodyRect());
    for (TInt row = ERowEmail; row <= ERowPassword; ++row)
        {
        CCoeControl* editor = Editor(row);
        const TRect field(RowRect(row));
        editor->SetRect(EditorRect(field));
        const TBool shown = field.iTl.iY >= body.iTl.iY && field.iBr.iY <= body.iBr.iY;
        if (shown != editor->IsVisible())
            {
            editor->MakeVisible(shown);
            DrawDeferred();   // the page's copy of the text goes or comes back
            }
        }
    FocusEditors();
    }

// The highlighted field's editor, if shown, has the focus (cursor, input);
// the other one loses it first, so only one is ever focused. No EDrawNow:
// the editors draw straight into the shared window; DrawDeferred() repaints.
void CWunderlandSignInPage::FocusEditors()
    {
    for (TInt row = ERowEmail; row <= ERowPassword; ++row)
        {
        CCoeControl* editor = Editor(row);
        if (row != iHighlighted && editor->IsFocused())
            {
            editor->SetFocus(EFalse);
            DrawDeferred();
            }
        }
    CCoeControl* editor = Editor(iHighlighted);
    const TBool focus = editor && editor->IsVisible() && IsActivated();
    if (focus && !editor->IsFocused())
        {
        editor->SetFocus(ETrue);
        DrawDeferred();
        }
    else if (!focus && editor && editor->IsFocused())
        {
        editor->SetFocus(EFalse);
        DrawDeferred();
        }
    }

void CWunderlandSignInPage::WrapTextL()
    {
    WrapL(*iHeading, KHeading, *iHeadingFont.Font(), *iHeadingLines);
    if (iHeadingLines->Count() > KMaxHeadingLines)
        {
        iHeadingLines->Delete(KMaxHeadingLines, iHeadingLines->Count() - KMaxHeadingLines);
        }
    WrapL(*iInfo, KInfo, *BodyFont(), *iInfoLines);
    if (iInfoLines->Count() > KMaxInfoLines)
        {
        iInfoLines->Delete(KMaxInfoLines, iInfoLines->Count() - KMaxInfoLines);
        }
    }

// WrapToArrayL() writes into the text it wraps (a _LIT panics KERN-EXEC 3),
// so it gets aBuf, a heap copy of aText refreshed each time. The lines
// point into aBuf.
void CWunderlandSignInPage::WrapL(HBufC& aBuf, const TDesC& aText, const CFont& aFont,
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
void CWunderlandSignInPage::SizeChanged()
    {
    if (!iEmail || !iPassword)
        {
        return;
        }
    UpdateFonts();
    TRAPD(err, WrapTextL());
    if (err != KErrNone)
        {
        iHeadingLines->Reset();
        iInfoLines->Reset();
        }
    iPassword->AknSetFont(*BodyFont());
    if (IsActivated())   // before that the edwin has no text view; ActivateL() does it
        {
        TRAP_IGNORE(UpdateEditorFormatL());   // only leaves on OOM; the old font stays
        }
    SetScroll(iScrollY);   // re-clamp
    if (iHighlighted >= 0)
        {
        EnsureVisible(iHighlighted);
        }
    LayoutEditors();
    }

TInt CWunderlandSignInPage::CountComponentControls() const
    {
    return iPassword ? 2 : 0;
    }

CCoeControl* CWunderlandSignInPage::ComponentControl(TInt aIndex) const
    {
    switch (aIndex)
        {
        case 0:
            return iEmail;
        case 1:
            return iPassword;
        default:
            return NULL;
        }
    }

// ---------------------------------------------------------------------------
// Input

// Up/Down move through the rows (into the first one when none is
// highlighted). OK in the e-mail field goes on to the password. A field
// being edited gets every other key (Left/Right move its cursor).
TKeyResponse CWunderlandSignInPage::OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType)
    {
    if (aType == EEventKey)
        {
        switch (aKeyEvent.iCode)
            {
            case EKeyUpArrow:
            case EKeyDownArrow:
                if (iHighlighted < 0)
                    {
                    SetHighlighted(ERowCreate);
                    }
                else
                    {
                    MoveHighlight(aKeyEvent.iCode == EKeyDownArrow ? 1 : -1);   // no wrapping
                    }
                return EKeyWasConsumed;
            case EKeyOK:
            case EKeyEnter:
                if (iHighlighted == ERowEmail)
                    {
                    SetHighlighted(ERowPassword);
                    }
                return EKeyWasConsumed;   // the button and the link do nothing yet
            default:
                break;
            }
        }
    CCoeControl* editor = Editor(iHighlighted);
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
// highlights it.
void CWunderlandSignInPage::HandlePointerEventL(const TPointerEvent& aPointerEvent)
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
            if (row == ERowEmail || row == ERowPassword)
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
                if (Editor(iHighlighted) && !IsFieldShown(iHighlighted))
                    {
                    SetHighlighted(-1);   // the edited field left the view
                    }
                return;   // not to the editor: no text selection while scrolling
                }
            break;
            }
        case TPointerEvent::EButton1Up:
            if (!iDragged)
                {
                const TInt row = RowAt(pos);
                if (row == ERowCreate || row == ERowForgot)
                    {
                    SetHighlighted(row);
                    }
                }
            iDragged = EFalse;
            break;
        default:
            break;
        }
    CCoeControl::HandlePointerEventL(aPointerEvent);   // to the editors
    }

// ---------------------------------------------------------------------------
// Drawing

void CWunderlandSignInPage::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    const TRect body(BodyRect());
    gc.SetClippingRect(body);
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KBackgroundColor());
    gc.DrawRect(body);

    const TInt left = body.iTl.iX + Px(KMargin);
    const TInt top = body.iTl.iY - iScrollY;
    DrawLines(gc, *iHeadingLines, *iHeadingFont.Font(), KHeadingColor(), left, HeadingLineHeight(),
              top + Px(KTopPad));
    DrawButton(gc);
    DrawLines(gc, *iInfoLines, *BodyFont(), KInfoColor(), left, BodyLineHeight(),
              top + RowTop(ERowCreate) + ButtonHeight() + Px(KInfoGap));
    DrawField(gc, ERowEmail, KEmailLabel);
    DrawField(gc, ERowPassword, KPasswordLabel);
    DrawLink(gc);

    if (ContentHeight() > body.Height())
        {
        DrawScrollBar(gc);
        }
    gc.CancelClippingRect();

    WunderlandDraw::DrawPageHeader(gc, HeaderRect(), KTitle);
    }

void CWunderlandSignInPage::DrawLines(CWindowGc& aGc, const CArrayFixFlat<TPtrC>& aLines,
                                      const CFont& aFont, const TRgb& aColor, TInt aLeft,
                                      TInt aLineHeight, TInt aTop) const
    {
    aGc.UseFont(&aFont);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(aColor);
    const TInt count = aLines.Count();
    for (TInt i = 0; i < count; ++i)
        {
        aGc.DrawText(aLines[i], TPoint(aLeft, aTop + aFont.AscentInPixels()));
        aTop += aLineHeight;
        }
    aGc.DiscardFont();
    }

// A Categories row with the text centred: 1px border, gradient inside.
void CWunderlandSignInPage::DrawButton(CWindowGc& aGc) const
    {
    const TRect button(RowRect(ERowCreate));
    const TBool highlighted = (iHighlighted == ERowCreate);
    const TRgb border(highlighted ? KHiBorderColor() : KButtonBorderColor());
    FillRoundGradient(aGc, button, border, border, KCornerRadius);
    TRect inner(button);
    inner.Shrink(1, 1);
    FillRoundGradient(aGc, inner,
                      highlighted ? KHiTopColor() : KButtonTopColor(),
                      highlighted ? KHiBottomColor() : KButtonBottomColor(),
                      KCornerRadius - 1);

    const CFont* font = ButtonFont();
    TBuf<KMaxDrawnText> text(KCreateText);
    AknTextUtils::ClipToFit(text, *font, button.Width() - 2 * Px(KMargin));
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(highlighted ? KHiTextColor() : KButtonTextColor());
    const TInt baseline = (button.Height() + font->AscentInPixels() - font->DescentInPixels()) / 2;
    aGc.DrawText(text, button, baseline, CGraphicsContext::ECenter);
    aGc.DiscardFont();
    }

// The label, then the box: grey border, or the accent frame while edited.
// The editor draws the text while it is shown; otherwise it is drawn here.
void CWunderlandSignInPage::DrawField(CWindowGc& aGc, TInt aRow, const TDesC& aLabel) const
    {
    const CFont* font = BodyFont();
    const TRect field(RowRect(aRow));
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KLabelColor());
    aGc.DrawText(aLabel, TPoint(field.iTl.iX,
                                BodyRect().iTl.iY - iScrollY + LabelTop(aRow) + font->AscentInPixels()));
    aGc.DiscardFont();

    aGc.SetPenStyle(CGraphicsContext::ENullPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(iHighlighted == aRow ? KAccentColor() : KFieldBorderColor());
    aGc.DrawRect(field);
    TRect inner(field);
    const TInt frame = (iHighlighted == aRow) ? KFocusFrame : 1;
    inner.Shrink(frame, frame);
    aGc.SetBrushColor(KFieldColor());
    aGc.DrawRect(inner);

    if (IsFieldShown(aRow))
        {
        return;
        }
    TBuf<KWunderlandMaxEmail> text;
    if (aRow == ERowEmail)
        {
        if (iEmail->TextLength() <= text.MaxLength())
            {
            iEmail->GetText(text);
            }
        }
    else
        {
        const TInt count = iPassword->Buffer().Length();
        for (TInt i = 0; i < count && text.Length() < text.MaxLength(); ++i)
            {
            text.Append(KSecretChar);
            }
        }
    const TRect editor(EditorRect(field));
    AknTextUtils::ClipToFit(text, *font, editor.Width());
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KFieldTextColor());
    aGc.DrawText(text, TPoint(editor.iTl.iX, editor.iTl.iY + font->AscentInPixels()));
    aGc.DiscardFont();
    }

// Underlined in the store's blue; white on blue when highlighted.
void CWunderlandSignInPage::DrawLink(CWindowGc& aGc) const
    {
    const TRect link(LinkRect());
    const TBool highlighted = (iHighlighted == ERowForgot);
    if (highlighted)
        {
        TRect back(link);
        back.Grow(Px(4), Px(2));
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(KLinkColor());
        aGc.DrawRect(back);
        }
    const CFont* font = BodyFont();
    TBuf<KMaxDrawnText> text(KForgotText);
    AknTextUtils::ClipToFit(text, *font, RowRect(ERowForgot).Width());
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(highlighted ? KRgbWhite : KLinkColor());
    aGc.SetUnderlineStyle(EUnderlineOn);
    aGc.DrawText(text, TPoint(link.iTl.iX, link.iTl.iY + font->AscentInPixels()));
    aGc.SetUnderlineStyle(EUnderlineOff);
    aGc.DiscardFont();
    }

void CWunderlandSignInPage::DrawScrollBar(CWindowGc& aGc) const
    {
    const TRect body(BodyRect());
    const TRect track(body.iBr.iX - KScrollBarWidth, body.iTl.iY, body.iBr.iX, body.iBr.iY);
    const TInt content = ContentHeight();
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
