// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDCONTENTLISTPAGE_H__
#define __WUNDERLANDCONTENTLISTPAGE_H__

#include <coecntrl.h>
#include "WunderlandPage.h"

class CWunderlandAppList;

// Full-screen list of a category's entries (or of a whole content type),
// shown instead of the tab bar and its pages: a header with the category's
// name, like a content type page, then the entries in the same list as the
// Home tab (a CWunderlandAppList; the owner fills it through List()).
// Non-window-owning. Its rows are the list's rows.
class CWunderlandContentListPage : public CCoeControl, public MWunderlandPage
    {
public:
    static CWunderlandContentListPage* NewL(const CCoeControl& aParent);
    ~CWunderlandContentListPage();

    CWunderlandAppList& List() const;
    void SetTitleL(const TDesC& aTitle);   // the header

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

private:
    CWunderlandContentListPage();
    void ConstructL(const CCoeControl& aParent);

    TRect HeaderRect() const;

private:
    HBufC* iTitle;                 // owned; never NULL after ConstructL
    CWunderlandAppList* iList;     // owned
    };

#endif // __WUNDERLANDCONTENTLISTPAGE_H__
