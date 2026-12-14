// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDUNINSTALLER_H__
#define __WUNDERLANDUNINSTALLER_H__

#include <e32base.h>
#include "WunderlandSwInst.h"

class MWunderlandUninstallerObserver
    {
public:
    // The installer closed after an uninstall StartL() began: removed,
    // cancelled by the user or failed (aError; the installer has already
    // shown its own message). What's installed may have changed.
    virtual void HandleUninstallDoneL(TUint32 aUid, TInt aError) = 0;
    };

// Removes an installed package with the software installer's usual UI
// (RSWInstLauncher::Uninstall, not the silent one): it asks "Remove ...?",
// shows its progress and its errors, chained over our app. No capability
// needed. One at a time.
class CWunderlandUninstaller : public CActive
    {
public:
    static CWunderlandUninstaller* NewL(MWunderlandUninstallerObserver& aObserver);
    ~CWunderlandUninstaller();

    // Opens the installer for aUid. Leaves if it can't start (the observer
    // isn't called then), KErrInUse while an uninstall runs.
    void StartL(TUint32 aUid);
    TBool IsBusy() const;

private: // from CActive
    void RunL();
    void DoCancel();
    TInt RunError(TInt aError);

private:
    CWunderlandUninstaller(MWunderlandUninstallerObserver& aObserver);
    void CloseLauncher();

private:
    MWunderlandUninstallerObserver& iObserver;
    SwiUI::RSWInstLauncher iLauncher;
    // Room in case 9.1's RSWInstLauncher is bigger than our declaration:
    // its constructor and Connect() write only what they know of
    TAny* iLauncherSpare[8];
    TBool iLauncherOpen;
    TUid iUid;                    // the package being removed (a member: the request reads it)
    };

#endif // __WUNDERLANDUNINSTALLER_H__
