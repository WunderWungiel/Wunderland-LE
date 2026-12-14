// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <apacmdln.h>
#include <apgcli.h>
#include <apgtask.h>
#include <coemain.h>
#include "WunderlandInstalled.h"
#include "WunderlandSisRegistry.h"

namespace
    {
    _LIT(KVersionFormat, "%d.%02d(%d)");

    // TVersion's fields are small ints: at most 17 characters, even negative.
    void Format(const TVersion& aVersion, TDes& aText)
        {
        TBuf<24> text;
        text.Format(KVersionFormat, aVersion.iMajor, aVersion.iMinor, aVersion.iBuild);
        aText.Copy(text.Left(aText.MaxLength()));
        }

    // ETrue and aVersion set if the package is installed.
    TBool FindL(TUid aUid, TDes& aVersion)
        {
        Swi::RSisRegistrySession session;
        User::LeaveIfError(session.Connect());
        CleanupClosePushL(session);
        TBool installed = session.IsInstalledL(aUid);
        if (installed)
            {
            Swi::RSisRegistryEntry entry;
            User::LeaveIfError(entry.Open(session, aUid));
            CleanupClosePushL(entry);
            const TVersion version(entry.VersionL());
            CleanupStack::PopAndDestroy(&entry);
            Format(version, aVersion);
            }
        CleanupStack::PopAndDestroy(&session);
        return installed;
        }
    }

TInt WunderlandInstalled::Find(TUint32 aUid, TDes& aVersion)
    {
    aVersion.Zero();
    TBool installed = EFalse;
    TRAPD(err, installed = FindL(TUid::Uid(aUid), aVersion));
    if (err != KErrNone)
        {
        aVersion.Zero();
        return err;
        }
    return installed ? KErrNone : KErrNotFound;
    }

void WunderlandInstalled::FormatVersion(const TVersion& aVersion, TDes& aText)
    {
    Format(aVersion, aText);
    }

TBool WunderlandInstalled::CanOpen(TUint32 aUid)
    {
    RApaLsSession ls;
    if (ls.Connect() != KErrNone)
        {
        return EFalse;
        }
    TApaAppInfo info;
    const TBool found = (ls.GetAppInfo(info, TUid::Uid(aUid)) == KErrNone);
    ls.Close();
    return found;
    }

void WunderlandInstalled::OpenL(TUint32 aUid)
    {
    const TUid uid(TUid::Uid(aUid));
    TApaTaskList tasks(CCoeEnv::Static()->WsSession());
    TApaTask task(tasks.FindApp(uid));
    if (task.Exists())
        {
        task.BringToForeground();
        return;
        }

    RApaLsSession ls;
    User::LeaveIfError(ls.Connect());
    CleanupClosePushL(ls);
    TApaAppInfo info;
    User::LeaveIfError(ls.GetAppInfo(info, uid));   // KErrNotFound: no such app
    CApaCommandLine* cmd = CApaCommandLine::NewLC();
    cmd->SetExecutableNameL(info.iFullName);
    cmd->SetCommandL(EApaCommandRun);
    User::LeaveIfError(ls.StartApp(*cmd));
    CleanupStack::PopAndDestroy(cmd);
    CleanupStack::PopAndDestroy(&ls);
    }
