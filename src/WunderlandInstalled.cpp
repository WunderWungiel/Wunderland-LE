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
    void FormatVersion(const TVersion& aVersion, TDes& aText)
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
            FormatVersion(version, aVersion);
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

// One registry session for all of them.
void WunderlandInstalled::ListL(RArray<TUint32>& aUids, CDesCArray& aVersions)
    {
    aUids.Reset();
    aVersions.Reset();
    Swi::RSisRegistrySession session;
    User::LeaveIfError(session.Connect());
    CleanupClosePushL(session);
    RArray<TUid> uids;
    CleanupClosePushL(uids);
    session.InstalledUidsL(uids);
    TBuf<KMaxVersionText> text;
    const TInt count = uids.Count();
    for (TInt i = 0; i < count; ++i)
        {
        Swi::RSisRegistryEntry entry;
        if (entry.Open(session, uids[i]) != KErrNone)
            {
            continue;   // removed meanwhile
            }
        TVersion version;
        TRAPD(err, version = entry.VersionL());
        entry.Close();
        if (err != KErrNone)
            {
            continue;
            }
        FormatVersion(version, text);
        aVersions.AppendL(text);
        const TInt appended = aUids.Append(uids[i].iUid);
        if (appended != KErrNone)
            {
            aVersions.Delete(aVersions.Count() - 1);   // keeps the two in step
            User::Leave(appended);
            }
        }
    CleanupStack::PopAndDestroy(&uids);
    CleanupStack::PopAndDestroy(&session);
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
