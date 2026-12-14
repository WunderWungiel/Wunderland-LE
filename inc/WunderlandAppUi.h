// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDAPPUI_H__
#define __WUNDERLANDAPPUI_H__

#include <aknappui.h>

class CWunderlandContainer;

class CWunderlandAppUi : public CAknAppUi
    {
public:
    void ConstructL();
    ~CWunderlandAppUi();
private: // from CEikAppUi
    void HandleCommandL(TInt aCommand);
    void HandleResourceChangeL(TInt aType);
private: // from MEikMenuObserver
    void DynInitMenuPaneL(TInt aResourceId, CEikMenuPane* aMenuPane);
private:
    CWunderlandContainer* iContainer;   // owned
    };

#endif // __WUNDERLANDAPPUI_H__
