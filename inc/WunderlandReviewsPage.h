#ifndef __WUNDERLANDREVIEWSPAGE_H__
#define __WUNDERLANDREVIEWSPAGE_H__

#include <coecntrl.h>
#include "WunderlandDrawUtils.h"

class CWunderlandApiResponse;
class CWunderlandItemPage;

// Full-screen list of published reviews. The item page supplies the rating
// and star images, and the container fetches more reviews when asked.
class CWunderlandReviewsPage : public CCoeControl
    {
public:
    static CWunderlandReviewsPage* NewL(const CCoeControl& aParent,
                                         const CWunderlandItemPage& aItem);
    ~CWunderlandReviewsPage();

    void SetItemL();
    void Reset();
    void AppendPageL(const CWunderlandApiResponse& aResponse);
    void SetLoadFailed();
    TBool RequestMore(TBool aRetry);  // near the end, or at the failed footer
    void Scroll(TInt aDirection);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();
    void HandlePointerEventL(const TPointerEvent& aEvent);

private:
    class CReview;
    enum TLoadState { EMore, ELoading, EFailed, EDone };

    CWunderlandReviewsPage(const CWunderlandItemPage& aItem);
    TRect HeaderRect() const;
    TRect ContentRect() const;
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
    RWunderlandFont iTextFont;
    TInt iTotal;                       // -1 until the first page arrives
    TInt iReviewsHeight;
    TLoadState iLoadState;
    TInt iScrollY;
    TInt iDragStartY;
    TInt iDragStartScroll;
    TBool iDragged;
    };

#endif // __WUNDERLANDREVIEWSPAGE_H__
