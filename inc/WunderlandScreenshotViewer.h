// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDSCREENSHOTVIEWER_H__
#define __WUNDERLANDSCREENSHOTVIEWER_H__

#include <coecntrl.h>
#include "WunderlandDrawUtils.h"
#include "WunderlandIconLoader.h"

class CFbsBitmap;
class CWunderlandItemPage;

// The screenshots of an item page, one at a time, on the whole view (over
// the item page, with its "Store menu" / "Back" softkeys): the screenshot
// fitted into the screen on black, "2 / 5" under it.
// It's an MWunderlandIconTarget: row i is screenshot i, loaded at the size
// that fills the screen (the owner adds the URLs to a loader of its own).
// Until a screenshot is loaded its thumbnail from the item page is shown
// stretched, or "Loading..." without one.
// Left/Right (fed by the owner to Move()) or a sideways swipe go to the
// previous / next one, without wrapping.
// Non-window-owning.
class CWunderlandScreenshotViewer : public CCoeControl, public MWunderlandIconTarget
    {
public:
    // aPage: where the count and the thumbnails come from; must outlive this.
    static CWunderlandScreenshotViewer* NewL(const CCoeControl& aParent, const CWunderlandItemPage& aPage);
    ~CWunderlandScreenshotViewer();

    void Reset();                 // drops the loaded screenshots (another item)
    void SetCurrent(TInt aIndex); // clamped to the item page's screenshots
    TInt Current() const;
    TBool Move(TInt aDelta);      // EFalse at either end

public: // from MWunderlandIconTarget
    TSize IconSize(TInt aRow, const TSize& aImageSize) const;
    void SetIcon(TInt aRow, CFbsBitmap* aBitmap, CFbsBitmap* aMask);
    TInt FirstVisible() const;    // the current one first

public: // from CCoeControl
    void HandlePointerEventL(const TPointerEvent& aPointerEvent);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;
    void SizeChanged();

private:
    enum { KMaxShots = 8 };       // CWunderlandItemPage::KMaxScreenshots

    CWunderlandScreenshotViewer(const CWunderlandItemPage& aPage);
    void ConstructL(const CCoeControl& aParent);
    TInt Count() const;
    TRect ImageRect() const;      // where the screenshot fits
    TRect CounterRect() const;    // "2 / 5"

private:
    const CWunderlandItemPage& iPage;
    TInt iCurrent;
    CFbsBitmap* iShots[KMaxShots];       // owned; NULL until loaded
    CFbsBitmap* iShotMasks[KMaxShots];   // owned
    RWunderlandFont iFont;
    TInt iSwipeStartX;
    };

#endif // __WUNDERLANDSCREENSHOTVIEWER_H__
