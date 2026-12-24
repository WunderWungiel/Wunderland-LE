// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDAPPUI_H__
#define __WUNDERLANDAPPUI_H__

#include <aknappui.h>
#include "WunderlandLink.h"

class CPeriodic;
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
    // A wunderland:// link that starts the app, as the command line's tail
    TBool ProcessCommandParametersL(TApaCommand aCommand, TFileName& aDocumentName, const TDesC8& aTail);
private: // from MCoeMessageObserver
    // A wunderland:// link while the app runs
    MCoeMessageObserver::TMessageResponse HandleMessageL(TUint32 aClientHandleOfTargetWindowGroup,
                                                         TUid aMessageUid, const TDesC8& aMessageParameters);
private: // from MEikMenuObserver
    void DynInitMenuPaneL(TInt aResourceId, CEikMenuPane* aMenuPane);
private:
    // Adds Send UI's "Send" (its label comes translated) after "Web page".
    void AddSendItemL(CEikMenuPane& aMenuPane);
    // The system's "Send" query, then the chosen service's editor with the
    // open item's name and web page.
    void SendItemL();
    // Opens the link's page, now or once no menu, query or wait note is open.
    // Does nothing if the link isn't valid.
    void OpenLinkL(const TDesC8& aLink);
    TBool OpenWaitingLinkL();   // EFalse: something is still open
    static TInt LinkTimerCallBack(TAny* aSelf);
private:
    CWunderlandContainer* iContainer;   // owned
    CSendUi* iSendUi;                   // owned; NULL until an item page's menu first opens
    CPeriodic* iLinkTimer;              // owned; runs while a link waits
    TWunderlandLink iLink;              // the waiting link; ENone: none
    };

#endif // __WUNDERLANDAPPUI_H__
