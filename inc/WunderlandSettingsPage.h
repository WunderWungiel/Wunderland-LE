// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDSETTINGSPAGE_H__
#define __WUNDERLANDSETTINGSPAGE_H__

#include <coecntrl.h>
#include "WunderlandPage.h"

class CFont;

// The Settings page, full screen (no tab bar): a light grey "Settings"
// header, then one rounded row per setting in the Categories style: the
// setting's name (bold, dark grey) and its value under it (smaller, grey).
// The highlighted row is dark grey with white text.
// Non-window-owning. Keys are fed by the parent (MoveHighlight); pointer
// events arrive through the parent. Reports EEventStateChanged to its
// observer when a tap highlights a row (the parent then changes it).
class CWunderlandSettingsPage : public CCoeControl, public MWunderlandPage
    {
public:
    enum TRow
        {
        ERowInstallTo,
        ERowPlatform,       // "Show apps for"
        ERowCount
        };

    static CWunderlandSettingsPage* NewL(const CCoeControl& aParent);
    ~CWunderlandSettingsPage();

    // The value under a row's name: "Ask every time", "Memory card (F:)",
    // "This phone (S60 5th Edition)"
    void SetValueL(TRow aRow, const TDesC& aValue);

public: // from MWunderlandPage
    TInt Count() const;
    TInt Highlighted() const;
    void SetHighlighted(TInt aIndex);
    TBool MoveHighlight(TInt aDelta);

public: // from CCoeControl
    void HandlePointerEventL(const TPointerEvent& aPointerEvent);

private: // from CCoeControl
    void Draw(const TRect& aRect) const;

private:
    CWunderlandSettingsPage();
    void ConstructL(const CCoeControl& aParent);

    const CFont* LabelFont() const;
    const CFont* ValueFont() const;
    TRect HeaderRect() const;
    TRect RowRect(TInt aIndex) const;
    TInt ItemAt(const TPoint& aPos) const;   // -1 if none
    void DrawRow(CWindowGc& aGc, TInt aIndex) const;

private:
    HBufC* iValues[ERowCount];  // owned; never NULL after construction
    TInt iHighlighted;
    TInt iPressed;              // row the touch went down on; -1: none
    };

#endif // __WUNDERLANDSETTINGSPAGE_H__
