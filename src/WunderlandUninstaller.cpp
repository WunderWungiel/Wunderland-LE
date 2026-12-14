// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include "WunderlandUninstaller.h"

CWunderlandUninstaller* CWunderlandUninstaller::NewL(MWunderlandUninstallerObserver& aObserver)
    {
    return new (ELeave) CWunderlandUninstaller(aObserver);
    }

CWunderlandUninstaller::CWunderlandUninstaller(MWunderlandUninstallerObserver& aObserver)
    : CActive(EPriorityStandard), iObserver(aObserver)
    {
    CActiveScheduler::Add(this);
    }

CWunderlandUninstaller::~CWunderlandUninstaller()
    {
    Cancel();
    CloseLauncher();
    }

TBool CWunderlandUninstaller::IsBusy() const
    {
    return IsActive();
    }

void CWunderlandUninstaller::StartL(TUint32 aUid)
    {
    if (IsActive())
        {
        User::Leave(KErrInUse);
        }
    CloseLauncher();
    User::LeaveIfError(iLauncher.Connect());
    iLauncherOpen = ETrue;
    iUid = TUid::Uid(static_cast<TInt>(aUid));
    iLauncher.Uninstall(iStatus, iUid, SwiUI::KSisxMimeType);
    SetActive();
    }

void CWunderlandUninstaller::RunL()
    {
    CloseLauncher();
    iObserver.HandleUninstallDoneL(static_cast<TUint32>(iUid.iUid), iStatus.Int());
    }

void CWunderlandUninstaller::DoCancel()
    {
    iLauncher.CancelAsyncRequest(SwiUI::ERequestUninstall);
    }

TInt CWunderlandUninstaller::RunError(TInt /*aError*/)
    {
    return KErrNone;   // the observer's own failure: nothing left to undo here
    }

void CWunderlandUninstaller::CloseLauncher()
    {
    if (iLauncherOpen)
        {
        iLauncher.Close();
        iLauncherOpen = EFalse;
        }
    }
