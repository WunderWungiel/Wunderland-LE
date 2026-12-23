// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDAPPUI_H__
#define __WUNDERLANDAPPUI_H__

#include <aknappui.h>

class CSendUi;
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
    // Adds Send UI's "Send" (its label comes translated) after "Web page".
    void AddSendItemL(CEikMenuPane& aMenuPane);
    // The system's "Send" query, then the chosen service's editor with the
    // open item's name and web page.
    void SendItemL();
private:
    CWunderlandContainer* iContainer;   // owned
    CSendUi* iSendUi;                   // owned; NULL until an item page's menu first opens
    };

#endif // __WUNDERLANDAPPUI_H__
