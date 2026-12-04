#ifndef __WUNDERLANDACCOUNTPAGE_H__
#define __WUNDERLANDACCOUNTPAGE_H__

#include <coecntrl.h>
#include "WunderlandPage.h"

// Account tab. Blank (white) for now: it has no rows, so the d-pad focus
// stays on the tab bar.
// Non-window-owning: lives inside the parent control's window.
class CWunderlandAccountPage : public CCoeControl, public MWunderlandPage
    {
public:
    static CWunderlandAccountPage* NewL(const CCoeControl& aParent);

public: // from MWunderlandPage
    TInt Count() const;
    TInt Highlighted() const;
    void SetHighlighted(TInt aIndex);
    TBool MoveHighlight(TInt aDelta);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;

private:
    void ConstructL(const CCoeControl& aParent);
    };

#endif // __WUNDERLANDACCOUNTPAGE_H__
