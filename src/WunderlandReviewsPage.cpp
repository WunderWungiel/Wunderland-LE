#include <aknutils.h>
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

    _LIT(KPageTitle, "Reviews of ");
    _LIT(KReviews, "Reviews");
    _LIT(KReviewsCount, "Reviews (%d)");
    _LIT(KBy, "By ");
    _LIT(KLoading, "Loading...");
    _LIT(KFailed, "Press Down or tap to retry");
    _LIT(KEmpty, "No written reviews");

    const TRgb KBorderColor(0xD4, 0xD4, 0xD4);
    const TRgb KSeparatorColor(0xE6, 0xE6, 0xE6);
    const TRgb KHeadingColor(0x5A, 0x5A, 0x5A);
    const TRgb KTextColor(0x50, 0x50, 0x50);
    const TRgb KDateColor(0x70, 0x70, 0x70);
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
    iTextFont.Close();
    }

void CWunderlandReviewsPage::SetItemL()
    {
    const TDesC& name = iItem.Title();
    HBufC* title = HBufC::NewL(KPageTitle().Length() + name.Length());
    TPtr text(title->Des());
    text.Append(KPageTitle);
    text.Append(name);
    Reset();
    iTitle = title;
    iLoadState = EMore;
    }

void CWunderlandReviewsPage::Reset()
    {
    iReviews.ResetAndDestroy();
    delete iTitle;
    iTitle = NULL;
    iTotal = -1;
    iReviewsHeight = 0;
    iLoadState = EDone;
    iScrollY = 0;
    iDragged = EFalse;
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
    if ((iLoadState == EMore && hidden <= Px(KPrefetchDistance)) ||
        (iLoadState == EFailed && aRetry && hidden <= 0))
        {
        iLoadState = ELoading;
        DrawDeferred();
        return ETrue;
        }
    return EFalse;
    }

void CWunderlandReviewsPage::Scroll(TInt aDirection)
    {
    SetScroll(iScrollY + aDirection * KScrollLines * TextLineHeight());
    }

void CWunderlandReviewsPage::HandlePointerEventL(const TPointerEvent& aEvent)
    {
    const TInt y = aEvent.iPosition.iY;
    switch (aEvent.iType)
        {
        case TPointerEvent::EButton1Down:
            iDragStartY = y;
            iDragStartScroll = iScrollY;
            iDragged = EFalse;
            break;
        case TPointerEvent::EDrag:
            if (iDragged || Abs(iDragStartY - y) >= KDragThreshold)
                {
                iDragged = ETrue;
                SetScroll(iDragStartScroll + iDragStartY - y);
                if (iLoadState == EMore)
                    {
                    ReportEventL(MCoeControlObserver::EEventStateChanged);
                    }
                }
            break;
        case TPointerEvent::EButton1Up:
            if (!iDragged && iLoadState == EFailed && ContentRect().Contains(aEvent.iPosition))
                {
                const TInt footerY = ContentRect().iTl.iY - iScrollY + BoxTop() + 1 + iReviewsHeight;
                if (y >= footerY && y < footerY + FooterHeight())
                    {
                    SetScroll(ContentHeight());
                    ReportEventL(MCoeControlObserver::EEventStateChanged);
                    }
                }
            break;
        default:
            break;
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

TInt CWunderlandReviewsPage::BoxTop() const
    {
    return Px(KMargin) + Max(WunderlandDraw::HeadingFont()->HeightInPixels(), iItem.List().StarsHeight())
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
        DrawDeferred();
        }
    }

void CWunderlandReviewsPage::SizeChanged()
    {
    iTextFont.Update(EAknLogicalFontSecondaryFont, KTextPercent, EFalse);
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

    const TInt top = content.iTl.iY - iScrollY;
    DrawHeading(gc, content, top);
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
        const TDesC& text = iLoadState == EDone ? KEmpty() : (iLoadState == EFailed ? KFailed() : KLoading());
        WunderlandDraw::DrawStatusText(gc, TRect(box.iTl.iX + Px(KPad), rowsTop + iReviewsHeight,
                                                box.iBr.iX - Px(KPad), box.iBr.iY - 1), text);
        }
    DrawScrollBar(gc, content);
    gc.CancelClippingRect();
    }

void CWunderlandReviewsPage::DrawHeading(CWindowGc& aGc, const TRect& aContent, TInt aTop) const
    {
    const CFont* font = WunderlandDraw::HeadingFont();
    const CWunderlandAppList& stars = iItem.List();
    TBuf<32> text(KReviews);
    if (iTotal >= 0)
        {
        text.Format(KReviewsCount, iTotal);
        }
    const TInt left = aContent.iTl.iX + Px(KMargin);
    const TInt top = aTop + Px(KMargin);
    const TInt height = Max(font->HeightInPixels(), stars.StarsHeight());
    aGc.UseFont(font);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(KHeadingColor);
    aGc.DrawText(text, TPoint(left, top + (height - font->HeightInPixels()) / 2 + font->AscentInPixels()));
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
        aGc.DrawText(author, TPoint(authorLeft, top + (authorH - font->HeightInPixels()) / 2
                                                + font->AscentInPixels()));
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
