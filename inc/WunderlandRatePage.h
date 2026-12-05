#ifndef __WUNDERLANDRATEPAGE_H__
#define __WUNDERLANDRATEPAGE_H__

#include <coecntrl.h>
#include "WunderlandDrawUtils.h"

// Rating an item, opened from the item page's reviews row (over the item
// page, with its "Store menu" / "Back" softkeys): the page header ("Rate
// <name>"), then a white box with five big stars and a blue "Rate" button
// under them.
// Two rows for the d-pad: the stars (Left/Right, fed by the owner to
// MoveStars(), choose; a blue frame shows the row has the highlight) and
// the button. On touch a tap (or a drag) on the stars chooses; a tap on the
// button highlights it and is reported to the observer as
// EEventStateChanged. The owner sends the rating itself (on OK, or on that
// event with the button highlighted).
// Non-window-owning.
class CWunderlandRatePage : public CCoeControl
    {
public:
    enum TRow
        {
        ERowStars,
        ERowButton,
        ERowCount
        };
    enum { KMaxStars = 5 };

    static CWunderlandRatePage* NewL(const CCoeControl& aParent);
    ~CWunderlandRatePage();

    // A new page: aTitle in the header, no stars chosen, the stars highlighted.
    void SetItemL(const TDesC& aTitle);
    TInt Stars() const;                // 0: none chosen yet
    // The user's own rating from the server: shown unless the user has
    // chosen meanwhile. 0 changes nothing.
    void ShowMine(TInt aStars);
    // Left/Right: one star less or more; EFalse at either end.
    TBool MoveStars(TInt aDelta);
    void SetStars(TInt aStars);        // by the user (a number key); clamped to 1-5

    TInt Highlighted() const;          // a TRow
    void SetHighlighted(TInt aRow);
    TBool MoveHighlight(TInt aDelta);  // no wrapping; EFalse at either end

public: // from CCoeControl
    void HandlePointerEventL(const TPointerEvent& aPointerEvent);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();

private:
    CWunderlandRatePage();
    void ConstructL(const CCoeControl& aParent);

    void UpdateFonts();
    void Layout();
    void Choose(TInt aStars);          // by the user: clamps, redraws
    TInt StarAt(TInt aX) const;        // 1-5 for a point on (or beside) the stars
    TRect HeaderRect() const;
    TRect StarRect(TInt aIndex) const; // 0-4
    void DrawStar(CWindowGc& aGc, const TRect& aRect, TBool aOn) const;
    void DrawButton(CWindowGc& aGc) const;

private:
    HBufC* iTitle;                     // owned; never NULL after ConstructL
    TInt iStars;                       // 0-5
    TBool iChosen;                     // the user chose: the server's rating doesn't replace it
    TInt iRow;                         // the highlighted TRow
    TBool iDragStars;                  // a touch on the stars: a drag goes on choosing
    TBool iButtonDown;                 // a touch went down on the button
    RWunderlandFont iBoldFont;         // the button's, as the item page's
    // Layout (from Layout()), window coordinates
    TRect iBox;
    TRect iStarsRow;                   // the five stars, centred in the box
    TInt iStarSide;
    TInt iStarGap;
    TRect iButton;
    };

#endif // __WUNDERLANDRATEPAGE_H__
