#ifndef __WUNDERLANDCHOICEPAGE_H__
#define __WUNDERLANDCHOICEPAGE_H__

#include <coecntrl.h>
#include "WunderlandPage.h"

class CWunderlandCategoryList;

// A full-screen page to pick one value of a setting: a light grey header
// bar with the setting's name, then the choices as a CWunderlandCategoryList
// (the Categories rows) in its choice look: no "»", a dot on the current
// value, an optional detail on the right of each row.
// Non-window-owning. Keys are fed by the parent (MoveHighlight); pointer
// events arrive through the parent. Reports EEventStateChanged to its
// observer when a tap highlights a row (the parent then takes that choice).
class CWunderlandChoicePage : public CCoeControl, public MWunderlandPage,
                              public MCoeControlObserver
    {
public:
    static CWunderlandChoicePage* NewL(const CCoeControl& aParent);
    ~CWunderlandChoicePage();

    // aTitle in the header bar, aHeading over the rows. Removes the rows.
    void ResetL(const TDesC& aTitle, const TDesC& aHeading);
    void AppendL(const TDesC& aName, const TDesC& aDetail);
    // The current value: dotted and highlighted; the list scrolls to it.
    void SetChosen(TInt aIndex);

public: // from MWunderlandPage
    TInt Count() const;
    TInt Highlighted() const;
    void SetHighlighted(TInt aIndex);
    TBool MoveHighlight(TInt aDelta);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();
    TInt CountComponentControls() const;
    CCoeControl* ComponentControl(TInt aIndex) const;

private: // from MCoeControlObserver
    void HandleControlEventL(CCoeControl* aControl, TCoeEvent aEventType);

private:
    CWunderlandChoicePage();
    void ConstructL(const CCoeControl& aParent);
    TRect HeaderRect() const;

private:
    HBufC* iTitle;                    // owned; never NULL after construction
    CWunderlandCategoryList* iList;   // owned
    };

#endif // __WUNDERLANDCHOICEPAGE_H__
