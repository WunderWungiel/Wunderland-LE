// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDDESCRIPTIONPAGE_H__
#define __WUNDERLANDDESCRIPTIONPAGE_H__

#include <coecntrl.h>
#include "WunderlandDrawUtils.h"

// An item's whole description, opened from the item page's ">>" (over the
// item page, with its "Store menu" / "Back" softkeys): the page header with
// the item's name (fixed), then, scrolling, the "Description" heading (as
// the item page's "Related items") and a white box with the text. Line
// breaks in the text are kept; a run of empty lines shows as one.
// Up/Down (fed by the owner to Scroll()) or a drag scroll it.
// Non-window-owning.
class CWunderlandDescriptionPage : public CCoeControl
    {
public:
    static CWunderlandDescriptionPage* NewL(const CCoeControl& aParent);
    ~CWunderlandDescriptionPage();

    // Shows aDescription under aTitle, scrolled to the top.
    void SetTextL(const TDesC& aTitle, const TDesC& aDescription);
    // aDirection: 1 down, -1 up, by a few lines. EFalse at that end.
    TBool Scroll(TInt aDirection);

public: // from CCoeControl
    void HandlePointerEventL(const TPointerEvent& aPointerEvent);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();

private:
    CWunderlandDescriptionPage();
    void ConstructL(const CCoeControl& aParent);

    void WrapL();                   // iLines from iText, for the current width
    TRect HeaderRect() const;       // the fixed page header
    TRect ContentRect() const;      // under it; scrolls
    TInt LineHeight() const;
    TInt BoxTop() const;            // content coordinates (0 = top, unscrolled)
    TInt ContentHeight() const;
    TInt TextWidth() const;
    void SetScroll(TInt aScrollY);  // clamps; redraws

private:
    HBufC* iTitle;                  // owned; never NULL after ConstructL
    // The description, "\n" between its lines, white space inside a line
    // collapsed; NULL: none
    HBufC* iText;                   // owned
    HBufC* iWrap;                   // owned; copy of iText the wrap writes into; iLines point into it
    CArrayFixFlat<TPtrC>* iLines;   // owned; an empty line between paragraphs
    RWunderlandFont iTextFont;      // as the item page's description
    TInt iScrollY;
    TInt iDragStartY;
    TInt iDragStartScroll;
    };

#endif // __WUNDERLANDDESCRIPTIONPAGE_H__
