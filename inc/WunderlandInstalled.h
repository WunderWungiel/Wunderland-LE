#ifndef __WUNDERLANDINSTALLED_H__
#define __WUNDERLANDINSTALLED_H__

#include <e32std.h>
#include <badesca.h>

// Longest installed-version text Find() writes ("255.99(65535)" and the like).
const TInt KMaxVersionText = 16;

// What's installed on the phone: the SIS registry (by package UID) and the
// application list (by app UID). Synchronous; only ListL() needs a
// capability (ReadUserData).
namespace WunderlandInstalled
    {
    // KErrNone if a package with this UID is installed, with aVersion set to its
    // version as "%d.%02d(%d)" (major.minor(build), e.g. "2.09(0)");
    // KErrNotFound if it isn't. Any other error (registry unavailable, leave) is
    // returned. Never leaves. aVersion: at least KMaxVersionText long.
    TInt Find(TUint32 aUid, TDes& aVersion);

    // Every installed package: its UID into aUids and its version, written as
    // Find() writes it, into aVersions at the same index. Both are emptied
    // first. A package whose version can't be read is left out. Leaves if
    // the registry can't be read.
    void ListL(RArray<TUint32>& aUids, CDesCArray& aVersions);

    // ETrue if an application is registered under this UID. EFalse on any error.
    TBool CanOpen(TUint32 aUid);

    // Brings the application to the foreground if it's running, otherwise starts
    // it. Leaves KErrNotFound if there's no application with this UID.
    void OpenL(TUint32 aUid);
    }

#endif // __WUNDERLANDINSTALLED_H__
