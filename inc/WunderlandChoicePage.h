// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDCHOICEPAGE_H__
#define __WUNDERLANDCHOICEPAGE_H__

#include <coecntrl.h>
#include "WunderlandPage.h"

class CWunderlandCategoryList;

// A full-screen page to pick one value of a setting: a light grey header
// bar with the setting's name, then the choices as a CWunderlandCategoryList
// (the Categories rows) in its choice look: no "»", a dot on the current
// value, an optional detail on the right of each row. In the plain look
// (SetChoiceMode(EFalse)) the rows have neither "»" nor a dot (My devices).
// Non-window-owning. Keys are fed by the parent (MoveHighlight); pointer
// events arrive through the parent. Reports EEventStateChanged to its
// observer when a tap highlights a row (the parent then takes that choice).
class CWunderlandChoicePage : public CCoeControl, public MWunderlandPage,
                              public MCoeControlObserver, public MWunderlandRetryObserver
    {
public:
    static CWunderlandChoicePage* NewL(const CCoeControl& aParent);
    ~CWunderlandChoicePage();

    // aTitle in the header bar, aHeading over the rows. Removes the rows.
    void ResetL(const TDesC& aTitle, const TDesC& aHeading);
    void AppendL(const TDesC& aName, const TDesC& aDetail);
    // The current value: dotted and highlighted; the list scrolls to it.
    void SetChosen(TInt aIndex);
    // ETrue (the default): the choice look. EFalse: the plain look. Rows
    // appended afterwards follow it.
    void SetChoiceMode(TBool aChoice);
    // A grey status line under the rows; KNullDesC hides it. aRetry: a tap
    // on it goes to the retry observer, with this page as aPage.
    void SetStatusL(const TDesC& aText, TBool aRetry);
    TBool CanRetry() const;
    void SetRetryObserver(MWunderlandRetryObserver* aObserver);   // not owned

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

private: // from MWunderlandRetryObserver
    void HandleRetryL(CCoeControl& aPage);

private:
    CWunderlandChoicePage();
    void ConstructL(const CCoeControl& aParent);
    TRect HeaderRect() const;

private:
    HBufC* iTitle;                    // owned; never NULL after construction
    CWunderlandCategoryList* iList;   // owned
    TBool iChoice;                    // the choice look (default) or the plain one
    MWunderlandRetryObserver* iRetryObserver;   // not owned
    };

#endif // __WUNDERLANDCHOICEPAGE_H__
