// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDREVIEWSPAGE_H__
#define __WUNDERLANDREVIEWSPAGE_H__

#include <coecntrl.h>
#include "WunderlandDrawUtils.h"

class CWunderlandApiResponse;
class CWunderlandItemPage;
class CEikEdwin;

// Rating and optional written review above the published reviews.
class CWunderlandReviewsPage : public CCoeControl
    {
public:
    static CWunderlandReviewsPage* NewL(const CCoeControl& aParent,
                                         const CWunderlandItemPage& aItem);
    ~CWunderlandReviewsPage();

    void ActivateL();
    void MakeVisible(TBool aVisible);
    void SetItemL();
    void Reset();
    void ReloadReviews();
    void AppendPageL(const CWunderlandApiResponse& aResponse);
    void SetLoadFailed();
    TBool RequestMore(TBool aRetry);  // near the end, or at the failed footer
    TInt Stars() const;
    TBool SubmitHighlighted() const;
    void FocusStars();
    void ShowMineL(TInt aStars, const TDesC& aText);
    void ReviewSavedL(TInt aStars, const TDesC& aText);
    HBufC* ChangedTextL() const; // owned; NULL preserves the existing review
    TKeyResponse OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType);

private: // from CCoeControl
    TInt CountComponentControls() const;
    CCoeControl* ComponentControl(TInt aIndex) const;
    void Draw(const TRect& aRect) const;
    void SizeChanged();
    void HandlePointerEventL(const TPointerEvent& aEvent);

private:
    class CReview;
    enum TLoadState { EMore, ELoading, EFailed, EDone };
    enum TRow { EStars, EText, ESubmit, EList };

    CWunderlandReviewsPage(const CWunderlandItemPage& aItem);
    TRect HeaderRect() const;
    TRect ContentRect() const;
    TRect ComposerRow(TRow aRow) const;
    TRect StarStrip() const;
    TInt StarAt(TInt aX) const;
    void ChooseStars(TInt aStars);
    void SetHighlighted(TRow aRow);
    void LayoutEditor();
    void SetReviewTextL(const TDesC& aText);
    void DrawComposer(CWindowGc& aGc) const;
    TInt BoxTop() const;
    TInt TextWidth() const;
    TInt TextLineHeight() const;
    TInt AuthorHeight() const;
    TInt ReviewHeight(const CReview& aReview) const;
    TInt FooterHeight() const;
    TInt ContentHeight() const;
    void SetScroll(TInt aScrollY);
    void DrawHeading(CWindowGc& aGc, const TRect& aContent, TInt aTop) const;
    void DrawReview(CWindowGc& aGc, const CReview& aReview, const TRect& aRow,
                    const TRect& aContent) const;
    void DrawScrollBar(CWindowGc& aGc, const TRect& aContent) const;

private:
    const CWunderlandItemPage& iItem;  // not owned
    RPointerArray<CReview> iReviews;
    HBufC* iTitle;
    CEikEdwin* iEditor;
    HBufC* iOriginalText;
    RWunderlandFont iTextFont;
    RWunderlandFont iButtonFont;   // iTextFont in bold: the Submit label
    TRow iRow;
    TRow iPressedRow;
    TInt iStars;
    TBool iStarsChosen;
    TInt iTotal;                       // published written reviews; -1 before the first page
    TInt iReviewsHeight;
    TLoadState iLoadState;
    TInt iScrollY;
    TInt iDragStartY;
    TInt iDragStartScroll;
    TBool iDragged;
    };

#endif // __WUNDERLANDREVIEWSPAGE_H__
