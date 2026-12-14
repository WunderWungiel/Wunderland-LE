// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <aknutils.h>
#include <eikedwin.h>
#include <txtetext.h>
#include <w32std.h>
#include "WunderlandApiClient.h"
#include "WunderlandAppList.h"
#include "WunderlandItemPage.h"
#include "WunderlandJson.h"
#include "WunderlandReviewsPage.h"

using WunderlandDraw::Px;

namespace
    {
    const TInt KMargin = 10;
    const TInt KHeadingGap = 6;
    const TInt KPad = 10;
    const TInt KStarsGap = 8;
    const TInt KLineGap = 2;
    const TInt KScrollLines = 3;
    const TInt KDragThreshold = 8;
    const TInt KPrefetchDistance = 48;
    const TInt KScrollBarWidth = 4;
    const TInt KMinThumbHeight = 8;
    const TInt KTextPercent = 90;
    const TInt KLineGranularity = 16;
    const TInt KMaxStars = 5;
    // The API allows 2,000 code points, each up to two UTF-16 units.
    const TInt KMaxEditorLength = 4000;
    const TInt KStarSide = 36;
    const TInt KStarPitch = 44;
    const TInt KStarPoints = 10;
    const TInt KStarX[KStarPoints] = { 0, 225, 951, 363, 588, 0, -588, -363, -951, -225 };
    const TInt KStarY[KStarPoints] = { -1000, -309, -309, 118, 809, 382, 809, 118, -309, -309 };

    _LIT(KPageTitle, "Reviews of ");
    using WunderlandDraw::KReviewsCount;
    _LIT(KBy, "By ");
    using WunderlandDraw::KLoadingText;
    _LIT(KFailed, "Press Down or tap to retry");
    _LIT(KEmpty, "No written reviews");
    _LIT(KReviewText, "Public review (optional)");
    _LIT(KSubmit, "Submit");

    const TRgb KBorderColor(WunderlandDraw::BorderColor());
    const TRgb KSeparatorColor(0xE6, 0xE6, 0xE6);
    const TRgb KHeadingColor(0x5A, 0x5A, 0x5A);
    const TRgb KTextColor(0x50, 0x50, 0x50);
    const TRgb KDateColor(0x70, 0x70, 0x70);
    const TRgb KFocusColor(0x10, 0x56, 0xB4);
    const TRgb KButtonTop(0x4A, 0x97, 0xF0);
    const TRgb KButtonFocused(0x08, 0x38, 0x7C);
    }

class CWunderlandReviewsPage::CReview : public CBase
    {
public:
    ~CReview()
        {
        delete iLines;
        delete iWrapped;
        delete iText;
        delete iAuthor;
        }

    void ConstructL(const TWunderlandReview& aReview)
        {
        const TDesC& name = aReview.Username();
        iAuthor = HBufC::NewL(KBy().Length() + name.Length());
        TPtr author(iAuthor->Des());
        author.Append(KBy);
        author.Append(name);
        iText = aReview.Text().AllocL();
        iRating = aReview.Rating();
        TTime edited;
        if (aReview.UpdatedAt(edited) == KErrNone)
            {
            edited += User::UTCOffset();   // the API's times are UTC
            edited.FormatL(iDate, TShortDateFormatSpec());
            }
        }

    // Keep a separate copy for the wrapping utility. Replace the old
    // lines only after the new layout is ready.
    void WrapL(TInt aWidth, const CFont& aFont)
        {
        HBufC* wrapped = iText->AllocLC();
        CArrayFixFlat<TPtrC>* lines = new (ELeave) CArrayFixFlat<TPtrC>(KLineGranularity);
        CleanupStack::PushL(lines);
        CArrayFixFlat<TPtrC>* paragraph = new (ELeave) CArrayFixFlat<TPtrC>(KLineGranularity);
        CleanupStack::PushL(paragraph);
        TInt start = 0;
        while (start < wrapped->Length())
            {
            const TPtrC rest(wrapped->Mid(start));
            const TInt newline = rest.Locate('\n');
            const TInt length = newline == KErrNotFound ? rest.Length() : newline;
            if (length == 0)
                {
                lines->AppendL(TPtrC());
                }
            else
                {
                paragraph->Reset();
                AknTextUtils::WrapToArrayL(rest.Left(length), aWidth, aFont, *paragraph);
                for (TInt i = 0; i < paragraph->Count(); ++i)
                    {
                    lines->AppendL(paragraph->At(i));
                    }
                }
            start += length + 1;
            }
        CleanupStack::PopAndDestroy(paragraph);
        CleanupStack::Pop(lines);
        CleanupStack::Pop(wrapped);
        delete iLines;
        delete iWrapped;
        iLines = lines;
        iWrapped = wrapped;
        }

    TInt LineCount() const { return iLines ? iLines->Count() : 0; }
    const TDesC& Line(TInt aIndex) const { return iLines->At(aIndex); }

    HBufC* iAuthor;
    TInt iRating;
    TBuf<KMaxShortDateFormatSpec * 2> iDate;
    TInt iTop;   // relative to the first review

private:
    HBufC* iText;
    HBufC* iWrapped;
    CArrayFixFlat<TPtrC>* iLines;
    };

CWunderlandReviewsPage* CWunderlandReviewsPage::NewL(const CCoeControl& aParent,
                                                     const CWunderlandItemPage& aItem)
    {
    CWunderlandReviewsPage* self = new (ELeave) CWunderlandReviewsPage(aItem);
    CleanupStack::PushL(self);
    self->SetContainerWindowL(aParent);
    self->iTextFont.Update(EAknLogicalFontSecondaryFont, KTextPercent, EFalse);
    self->iButtonFont.Update(EAknLogicalFontSecondaryFont, KTextPercent, ETrue);
    self->iEditor = new (ELeave) CEikEdwin;
    self->iEditor->SetContainerWindowL(*self);
    self->iEditor->ConstructL(CEikEdwin::ENoAutoSelection, 0, KMaxEditorLength, 2);
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandReviewsPage::CWunderlandReviewsPage(const CWunderlandItemPage& aItem)
    : iItem(aItem), iTotal(-1), iLoadState(EDone)
    {
    }

CWunderlandReviewsPage::~CWunderlandReviewsPage()
    {
    iReviews.ResetAndDestroy();
    iReviews.Close();
    delete iTitle;
    delete iOriginalText;
    delete iEditor;
    iTextFont.Close();
    iButtonFont.Close();
    }

void CWunderlandReviewsPage::ActivateL()
    {
    CCoeControl::ActivateL();
    iEditor->SetSkinBackgroundControlContextL(NULL);
    iEditor->SetBackgroundColorL(KRgbWhite);
    TMargins8 margins;
    margins.SetAllValuesTo(0);
    iEditor->SetBorderViewMargins(margins);
    LayoutEditor();
    }

void CWunderlandReviewsPage::MakeVisible(TBool aVisible)
    {
    CCoeControl::MakeVisible(aVisible);
    LayoutEditor();
    }

TInt CWunderlandReviewsPage::CountComponentControls() const
    {
    return 1;
    }

CCoeControl* CWunderlandReviewsPage::ComponentControl(TInt aIndex) const
    {
    return aIndex == 0 ? iEditor : NULL;
    }

void CWunderlandReviewsPage::SetItemL()
    {
    iEditor->SetTextL(&KNullDesC());
    const TDesC& name = iItem.Title();
    HBufC* title = HBufC::NewL(KPageTitle().Length() + name.Length());
    TPtr text(title->Des());
    text.Append(KPageTitle);
    text.Append(name);
    Reset();
    iTitle = title;
    ReloadReviews();
    }

void CWunderlandReviewsPage::Reset()
    {
    iReviews.ResetAndDestroy();
    delete iTitle;
    iTitle = NULL;
    delete iOriginalText;
    iOriginalText = NULL;
    iTotal = -1;
    iReviewsHeight = 0;
    iLoadState = EDone;
    iScrollY = 0;
    iDragged = EFalse;
    iRow = EStars;
    iPressedRow = EList;
    iStars = 0;
    iStarsChosen = EFalse;
    }

void CWunderlandReviewsPage::ReloadReviews()
    {
    iReviews.ResetAndDestroy();
    iTotal = -1;
    iReviewsHeight = 0;
    iLoadState = EMore;
    SetScroll(iScrollY);
    DrawDeferred();
    }

TInt CWunderlandReviewsPage::Stars() const
    {
    return iStars;
    }

TBool CWunderlandReviewsPage::SubmitHighlighted() const
    {
    return iRow == ESubmit;
    }

void CWunderlandReviewsPage::FocusStars()
    {
    SetHighlighted(EStars);
    }

void CWunderlandReviewsPage::SetReviewTextL(const TDesC& aText)
    {
    HBufC* text = aText.AllocLC();
    TPtr editorText(text->Des());
    for (TInt i = 0; i < editorText.Length(); ++i)
        {
        if (editorText[i] == '\n')
            {
            editorText[i] = CEditableText::EParagraphDelimiter;
            }
        }
    iEditor->SetTextL(text);
    CleanupStack::PopAndDestroy(text);
    }

void CWunderlandReviewsPage::ShowMineL(TInt aStars, const TDesC& aText)
    {
    if (!iStarsChosen)
        {
        iStars = aStars;
        }
    HBufC* original = aText.AllocLC();
    if (iEditor->TextLength() == 0)
        {
        SetReviewTextL(aText);
        }
    CleanupStack::Pop(original);
    delete iOriginalText;
    iOriginalText = original;
    DrawDeferred();
    }

// The server's answer is now the user's rating: it replaces any stars picked
// here (0 after a deletion: none).
void CWunderlandReviewsPage::ReviewSavedL(TInt aStars, const TDesC& aText)
    {
    iStarsChosen = EFalse;
    SetReviewTextL(aText);
    ShowMineL(aStars, aText);
    }

HBufC* CWunderlandReviewsPage::ChangedTextL() const
    {
    HBufC* text = HBufC::NewLC(iEditor->TextLength());
    TPtr value(text->Des());
    iEditor->GetText(value);
    for (TInt i = 0; i < value.Length(); ++i)
        {
        if (value[i] == CEditableText::EParagraphDelimiter || value[i] == CEditableText::ELineBreak)
            {
            value[i] = '\n';
            }
        }
    const TDesC& original = iOriginalText ? *iOriginalText : KNullDesC();
    if (value == original)
        {
        CleanupStack::PopAndDestroy(text);
        return NULL;
        }
    CleanupStack::Pop(text);
    return text;
    }

void CWunderlandReviewsPage::AppendPageL(const CWunderlandApiResponse& aResponse)
    {
    if (!aResponse.Data() || aResponse.Data()->Type() != CWunderlandJsonValue::EArray)
        {
        User::Leave(KErrCorrupt);
        }
    const TInt oldCount = iReviews.Count();
    const TInt pageCount = aResponse.Count();
    const TInt width = TextWidth();
    const CFont* font = iTextFont.Font();
    TInt height = iReviewsHeight;
    TRAPD(err,
        for (TInt i = 0; i < pageCount; ++i)
            {
            CReview* review = new (ELeave) CReview;
            CleanupStack::PushL(review);
            review->ConstructL(TWunderlandReview(aResponse.ItemAt(i)));
            review->WrapL(width, *font);
            review->iTop = height;
            iReviews.AppendL(review);
            CleanupStack::Pop(review);
            height += ReviewHeight(*review);
            }
    );
    if (err != KErrNone)
        {
        // A retry must start at the same page without duplicating any rows.
        for (TInt i = iReviews.Count() - 1; i >= oldCount; --i)
            {
            delete iReviews[i];
            iReviews.Remove(i);
            }
        User::Leave(err);
        }
    const TWunderlandPageMeta meta = aResponse.Meta();
    iTotal = meta.Total();
    iReviewsHeight = height;
    iLoadState = pageCount > 0 && meta.HasNextPage() ? EMore : EDone;
    SetScroll(iScrollY);
    DrawDeferred();
    }

void CWunderlandReviewsPage::SetLoadFailed()
    {
    iLoadState = EFailed;
    DrawDeferred();
    }

TBool CWunderlandReviewsPage::RequestMore(TBool aRetry)
    {
    const TInt hidden = ContentHeight() - iScrollY - ContentRect().Height();
    if ((iLoadState == EMore && (iTotal < 0 || hidden <= Px(KPrefetchDistance))) ||
        (iLoadState == EFailed && aRetry && hidden <= 0))
        {
        iLoadState = ELoading;
        DrawDeferred();
        return ETrue;
        }
    return EFalse;
    }

void CWunderlandReviewsPage::ChooseStars(TInt aStars)
    {
    iStars = Max(1, Min(aStars, KMaxStars));
    iStarsChosen = ETrue;
    DrawDeferred();
    }

void CWunderlandReviewsPage::SetHighlighted(TRow aRow)
    {
    iRow = aRow;
    if (aRow != EList)
        {
        const TRect body(ContentRect());
        const TRect row(ComposerRow(aRow));
        if (aRow == EStars)
            {
            SetScroll(0);
            }
        else if (row.iTl.iY < body.iTl.iY)
            {
            SetScroll(iScrollY + row.iTl.iY - body.iTl.iY);
            }
        else if (row.iBr.iY > body.iBr.iY)
            {
            SetScroll(iScrollY + row.iBr.iY - body.iBr.iY);
            }
        }
    LayoutEditor();
    DrawDeferred();
    }

TKeyResponse CWunderlandReviewsPage::OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType)
    {
    if (aType == EEventKey)
        {
        const TInt code = aKeyEvent.iCode;
        if (code == EKeyDownArrow || code == EKeyUpArrow)
            {
            const TBool down = code == EKeyDownArrow;
            if (iRow != EList)
                {
                SetHighlighted(static_cast<TRow>(Max(0, iRow + (down ? 1 : -1))));
                }
            if (iRow == EList)
                {
                if (!down && iScrollY == 0)
                    {
                    SetHighlighted(ESubmit);
                    }
                else
                    {
                    const TInt step = KScrollLines * TextLineHeight();
                    SetScroll(iScrollY + (down ? step : -step));
                    if (!down && iScrollY == 0)
                        {
                        SetHighlighted(ESubmit);
                        }
                    }
                if (iRow == EList)
                    {
                    ReportEventL(MCoeControlObserver::EEventStateChanged);
                    }
                }
            return EKeyWasConsumed;
            }
        if (code == EKeyOK || (code == EKeyEnter && iRow != EText))
            {
            if (iRow == EStars)
                {
                SetHighlighted(EText);
                }
            else if (iRow == EText)
                {
                SetHighlighted(ESubmit);
                }
            else
                {
                ReportEventL(MCoeControlObserver::EEventStateChanged);
                }
            return EKeyWasConsumed;
            }
        if (iRow != EText && code >= '1' && code <= '5')
            {
            SetHighlighted(EStars);
            ChooseStars(code - '0');
            return EKeyWasConsumed;
            }
        if (iRow == EStars && (code == EKeyLeftArrow || code == EKeyRightArrow))
            {
            ChooseStars(iStars + (code == EKeyRightArrow ? 1 : -1));
            return EKeyWasConsumed;
            }
        }
    return iEditor->IsFocused() ? iEditor->OfferKeyEventL(aKeyEvent, aType) : EKeyWasNotConsumed;
    }

void CWunderlandReviewsPage::HandlePointerEventL(const TPointerEvent& aEvent)
    {
    const TPoint pos(aEvent.iPosition);
    const TInt y = pos.iY;
    const TBool inBody = ContentRect().Contains(pos);
    switch (aEvent.iType)
        {
        case TPointerEvent::EButton1Down:
            iDragStartY = y;
            iDragStartScroll = iScrollY;
            iDragged = EFalse;
            iPressedRow = EList;
            if (inBody && ComposerRow(EStars).Contains(pos))
                {
                // Beside the stars only highlights the row; a drag from
                // there scrolls the page (it would pick 1 or 5 stars)
                SetHighlighted(EStars);
                if (StarStrip().Contains(pos))
                    {
                    iPressedRow = EStars;
                    ChooseStars(StarAt(pos.iX));
                    }
                }
            else if (inBody && ComposerRow(EText).Contains(pos))
                {
                iPressedRow = EText;
                SetHighlighted(EText);
                }
            else if (inBody && ComposerRow(ESubmit).Contains(pos))
                {
                iPressedRow = ESubmit;
                }
            break;
        case TPointerEvent::EDrag:
            if (iPressedRow == EStars)
                {
                ChooseStars(StarAt(pos.iX));
                }
            else if (iPressedRow != EText && (iDragged || Abs(iDragStartY - y) >= KDragThreshold))
                {
                iDragged = ETrue;
                SetHighlighted(EList);
                SetScroll(iDragStartScroll + iDragStartY - y);
                if (iLoadState == EMore)
                    {
                    ReportEventL(MCoeControlObserver::EEventStateChanged);
                    }
                }
            break;
        case TPointerEvent::EButton1Up:
            if (!iDragged && inBody && iPressedRow == ESubmit && ComposerRow(ESubmit).Contains(pos))
                {
                SetHighlighted(ESubmit);
                ReportEventL(MCoeControlObserver::EEventStateChanged);
                }
            else if (!iDragged && inBody && iLoadState == EFailed)
                {
                const TInt footerY = ContentRect().iTl.iY - iScrollY + BoxTop() + 1 + iReviewsHeight;
                if (y >= footerY && y < footerY + FooterHeight())
                    {
                    SetHighlighted(EList);
                    SetScroll(ContentHeight());
                    ReportEventL(MCoeControlObserver::EEventStateChanged);
                    }
                }
            break;
        default:
            break;
        }
    if (iPressedRow == EText)
        {
        CCoeControl::HandlePointerEventL(aEvent);
        }
    }

TRect CWunderlandReviewsPage::HeaderRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl, TSize(rect.Width(), WunderlandDraw::PageHeaderHeight()));
    }

TRect CWunderlandReviewsPage::ContentRect() const
    {
    const TRect rect(Rect());
    return TRect(rect.iTl.iX, HeaderRect().iBr.iY, rect.iBr.iX, rect.iBr.iY);
    }

TRect CWunderlandReviewsPage::ComposerRow(TRow aRow) const
    {
    const TRect body(ContentRect());
    const TInt left = body.iTl.iX + Px(KMargin);
    const TInt right = body.iBr.iX - Px(KMargin);
    const TInt top = body.iTl.iY - iScrollY + Px(KMargin);
    const TInt starBottom = top + Px(KStarPitch);
    const TInt textTop = starBottom + Px(KHeadingGap);
    const TInt textBottom = textTop + 3 * TextLineHeight() + Px(KHeadingGap);
    const TInt submitTop = textBottom + Px(KHeadingGap);
    if (aRow == EStars)
        {
        return TRect(left, top, right, starBottom);
        }
    if (aRow == EText)
        {
        return TRect(left, textTop, right, textBottom);
        }
    const TInt width = Min(right - left, Px(120));
    const TInt x = left + (right - left - width) / 2;
    return TRect(x, submitTop, x + width, submitTop + TextLineHeight() + Px(12));
    }

TRect CWunderlandReviewsPage::StarStrip() const
    {
    const TRect row(ComposerRow(EStars));
    const TInt width = KMaxStars * Px(KStarPitch);
    return TRect(TPoint(row.Center().iX - width / 2, row.iTl.iY), TSize(width, row.Height()));
    }

TInt CWunderlandReviewsPage::StarAt(TInt aX) const
    {
    return (aX - StarStrip().iTl.iX) / Max(1, Px(KStarPitch)) + 1;
    }

void CWunderlandReviewsPage::LayoutEditor()
    {
    if (!iEditor || !IsActivated())
        {
        return;
        }
    const TRect body(ContentRect());
    const TRect field(ComposerRow(EText));
    const TInt inset = Px(KHeadingGap);
    iEditor->SetRect(TRect(field.iTl.iX + inset, field.iTl.iY + TextLineHeight() + 1,
                          field.iBr.iX - inset, field.iBr.iY - 1));
    const TBool shown = IsVisible() && field.iTl.iY >= body.iTl.iY && field.iBr.iY <= body.iBr.iY;
    iEditor->MakeVisible(shown);
    iEditor->SetFocus(shown && iRow == EText);
    }

TInt CWunderlandReviewsPage::BoxTop() const
    {
    return ComposerRow(ESubmit).iBr.iY - ContentRect().iTl.iY + iScrollY
        + Px(KMargin) + Max(WunderlandDraw::HeadingFont()->HeightInPixels(), iItem.List().StarsHeight())
        + Px(KHeadingGap);
    }

TInt CWunderlandReviewsPage::TextWidth() const
    {
    return Max(1, Rect().Width() - 2 * (Px(KMargin) + 1 + Px(KPad)));
    }

TInt CWunderlandReviewsPage::TextLineHeight() const
    {
    return iTextFont.Font()->HeightInPixels() + KLineGap;
    }

TInt CWunderlandReviewsPage::AuthorHeight() const
    {
    return Max(iTextFont.Font()->HeightInPixels(), iItem.List().StarsHeight()) + KLineGap;
    }

TInt CWunderlandReviewsPage::ReviewHeight(const CReview& aReview) const
    {
    return 2 * Px(KPad) + AuthorHeight() + (1 + aReview.LineCount()) * TextLineHeight();
    }

TInt CWunderlandReviewsPage::FooterHeight() const
    {
    return iLoadState != EDone || iReviews.Count() == 0 ? 2 * Px(KPad) + TextLineHeight() : 0;
    }

TInt CWunderlandReviewsPage::ContentHeight() const
    {
    return BoxTop() + 2 + iReviewsHeight + FooterHeight() + Px(KMargin);
    }

void CWunderlandReviewsPage::SetScroll(TInt aScrollY)
    {
    const TInt maxScroll = Max(0, ContentHeight() - ContentRect().Height());
    const TInt scroll = Min(Max(aScrollY, 0), maxScroll);
    if (scroll != iScrollY)
        {
        iScrollY = scroll;
        LayoutEditor();
        DrawDeferred();
        }
    }

void CWunderlandReviewsPage::SizeChanged()
    {
    iTextFont.Update(EAknLogicalFontSecondaryFont, KTextPercent, EFalse);
    iButtonFont.Update(EAknLogicalFontSecondaryFont, KTextPercent, ETrue);
    const TInt width = TextWidth();
    const CFont* font = iTextFont.Font();
    TInt height = 0;
    for (TInt i = 0; i < iReviews.Count(); ++i)
        {
        CReview& review = *iReviews[i];
        TRAP_IGNORE(review.WrapL(width, *font));
        review.iTop = height;
        height += ReviewHeight(review);
        }
    iReviewsHeight = height;
    SetScroll(iScrollY);
    LayoutEditor();
    }

void CWunderlandReviewsPage::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    const TDesC& title = iTitle ? *iTitle : KNullDesC();
    WunderlandDraw::DrawPageHeader(gc, HeaderRect(), title);
    const TRect content(ContentRect());
    gc.SetClippingRect(content);
    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(WunderlandDraw::PageColor());
    gc.DrawRect(content);

    DrawComposer(gc);
    const TInt top = content.iTl.iY - iScrollY;
    DrawHeading(gc, content, ComposerRow(ESubmit).iBr.iY);
    const TRect box(content.iTl.iX + Px(KMargin), top + BoxTop(),
                    content.iBr.iX - Px(KMargin), top + ContentHeight() - Px(KMargin));
    gc.SetPenStyle(CGraphicsContext::ESolidPen);
    gc.SetPenColor(KBorderColor);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KRgbWhite);
    gc.DrawRect(box);

    const TInt rowsTop = box.iTl.iY + 1;
    for (TInt i = 0; i < iReviews.Count(); ++i)
        {
        const CReview& review = *iReviews[i];
        const TInt y = rowsTop + review.iTop;
        if (y >= content.iBr.iY)
            {
            break;
            }
        const TRect row(box.iTl.iX + 1, y, box.iBr.iX - 1, y + ReviewHeight(review));
        if (row.iBr.iY > content.iTl.iY)
            {
            DrawReview(gc, review, row, content);
            }
        }

    if (FooterHeight() > 0)
        {
        const TDesC& text = iLoadState == EDone ? KEmpty() : (iLoadState == EFailed ? KFailed() : KLoadingText());
        WunderlandDraw::DrawStatusText(gc, TRect(box.iTl.iX + Px(KPad), rowsTop + iReviewsHeight,
                                                box.iBr.iX - Px(KPad), box.iBr.iY - 1), text);
        }
    DrawScrollBar(gc, content);
    gc.CancelClippingRect();
    }

void CWunderlandReviewsPage::DrawComposer(CWindowGc& aGc) const
    {
    const TRect strip(StarStrip());
    const TInt radius = Px(KStarSide) / 2;
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    for (TInt i = 0; i < KMaxStars; ++i)
        {
        const TInt x = strip.iTl.iX + i * Px(KStarPitch) + Px(KStarPitch) / 2;
        const TInt y = strip.Center().iY + radius / 10;
        TPoint points[KStarPoints];
        for (TInt j = 0; j < KStarPoints; ++j)
            {
            points[j] = TPoint(x + KStarX[j] * radius / 1000, y + KStarY[j] * radius / 1000);
            }
        aGc.SetPenColor(i < iStars ? TRgb(0xC8, 0x8A, 0) : TRgb(0xB0, 0xB0, 0xB0));
        aGc.SetBrushColor(i < iStars ? TRgb(0xF7, 0xB5, 0) : TRgb(0xE2, 0xE2, 0xE2));
        aGc.DrawPolygon(points, KStarPoints);
        }
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    if (iRow == EStars)
        {
        aGc.SetPenColor(KFocusColor);
        aGc.DrawRect(strip);
        }

    TRect field(ComposerRow(EText));
    const CFont* font = iTextFont.Font();
    aGc.UseFont(font);
    aGc.SetPenColor(KHeadingColor);
    aGc.DrawText(KReviewText, TPoint(field.iTl.iX, field.iTl.iY + font->AscentInPixels()));
    field.iTl.iY += TextLineHeight();
    aGc.SetPenColor(iRow == EText ? KFocusColor : KBorderColor);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(KRgbWhite);
    aGc.DrawRect(field);
    aGc.DiscardFont();

    const TRect button(ComposerRow(ESubmit));
    WunderlandDraw::FillGradient(aGc, button, iRow == ESubmit ? KFocusColor : KButtonTop,
                                iRow == ESubmit ? KButtonFocused : KFocusColor);
    const CFont* buttonFont = iButtonFont.Font();   // bold, like the other pages' buttons
    aGc.UseFont(buttonFont);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KRgbWhite);
    const TInt baseline = WunderlandDraw::CentredBaseline(*buttonFont, button.Height());
    aGc.DrawText(KSubmit, button, baseline, CGraphicsContext::ECenter);
    aGc.DiscardFont();
    }

void CWunderlandReviewsPage::DrawHeading(CWindowGc& aGc, const TRect& aContent, TInt aTop) const
    {
    const CFont* font = WunderlandDraw::HeadingFont();
    const CWunderlandAppList& stars = iItem.List();
    TBuf<24> text;
    text.Format(KReviewsCount, iItem.RatingCount());
    const TInt left = aContent.iTl.iX + Px(KMargin);
    const TInt top = aTop + Px(KMargin);
    const TInt height = Max(font->HeightInPixels(), stars.StarsHeight());
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KHeadingColor);
    aGc.DrawText(text, TPoint(left, top + WunderlandDraw::CentredBaseline(*font, height)));   // level with the stars
    aGc.DiscardFont();
    const TInt starX = left + font->TextWidthInPixels(text) + Px(KStarsGap);
    if (starX + stars.StarsWidth() <= aContent.iBr.iX - Px(KMargin))
        {
        stars.DrawStars(aGc, iItem.Rating(), TPoint(starX, top + (height - stars.StarsHeight()) / 2));
        }
    }

void CWunderlandReviewsPage::DrawReview(CWindowGc& aGc, const CReview& aReview, const TRect& aRow,
                                       const TRect& aContent) const
    {
    const CFont* font = iTextFont.Font();
    const CWunderlandAppList& stars = iItem.List();
    const TInt left = aRow.iTl.iX + Px(KPad);
    const TInt top = aRow.iTl.iY + Px(KPad);
    const TInt authorH = AuthorHeight() - KLineGap;
    stars.DrawStars(aGc, aReview.iRating, TPoint(left, top + (authorH - stars.StarsHeight()) / 2));
    const TInt authorLeft = left + stars.StarsWidth() + Px(KStarsGap);
    const TInt authorWidth = aRow.iBr.iX - Px(KPad) - authorLeft;
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KTextColor);
    if (authorWidth > 0)
        {
        TBuf<128> author(aReview.iAuthor->Left(128));
        AknTextUtils::ClipToFit(author, *font, authorWidth);
        aGc.DrawText(author, TPoint(authorLeft, top + WunderlandDraw::CentredBaseline(*font, authorH)));
        }
    TInt y = top + AuthorHeight();
    aGc.SetPenColor(KDateColor);
    aGc.DrawText(aReview.iDate, TPoint(left, y + font->AscentInPixels()));
    y += TextLineHeight();
    aGc.SetPenColor(KTextColor);
    const TInt lineH = TextLineHeight();
    TRect textClip(left, aContent.iTl.iY, aRow.iBr.iX - Px(KPad), aContent.iBr.iY);
    aGc.SetClippingRect(textClip);
    for (TInt i = 0; i < aReview.LineCount() && y < aContent.iBr.iY; ++i, y += lineH)
        {
        if (y + lineH > aContent.iTl.iY)
            {
            aGc.DrawText(aReview.Line(i), TPoint(left, y + font->AscentInPixels()));
            }
        }
    aGc.SetClippingRect(aContent);
    aGc.DiscardFont();
    if (aReview.iTop + aRow.Height() < iReviewsHeight || FooterHeight() > 0)
        {
        aGc.SetPenColor(KSeparatorColor);
        aGc.DrawLine(TPoint(aRow.iTl.iX, aRow.iBr.iY - 1), TPoint(aRow.iBr.iX, aRow.iBr.iY - 1));
        }
    }

void CWunderlandReviewsPage::DrawScrollBar(CWindowGc& aGc, const TRect& aContent) const
    {
    const TInt height = ContentHeight();
    const TInt view = aContent.Height();
    if (height <= view || view <= 0)
        {
        return;
        }
    const TRect track(aContent.iBr.iX - 1 - KScrollBarWidth, aContent.iTl.iY,
                      aContent.iBr.iX - 1, aContent.iBr.iY);
    const TInt thumbH = Min(view, Max(KMinThumbHeight, view * view / height));
    const TInt thumbY = track.iTl.iY + (view - thumbH) * TInt64(iScrollY) / (height - view);
    aGc.SetPenStyle(CGraphicsContext::ENullPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(TRgb(0xDC, 0xDC, 0xDC));
    aGc.DrawRect(track);
    aGc.SetBrushColor(TRgb(0x8A, 0x8A, 0x8A));
    aGc.DrawRect(TRect(track.iTl.iX + 1, thumbY, track.iBr.iX - 1, thumbY + thumbH));
    }
