// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDINSTALLED_H__
#define __WUNDERLANDINSTALLED_H__

#include <e32std.h>
#include <badesca.h>

// Longest installed-version text Find() writes ("255.99(65535)" and the like).
const TInt KMaxVersionText = 16;

// What's installed on the phone: the SIS registry (by package UID) and the
// application list (by app UID). Synchronous; no capability needed.
// (The list of every package is read by CWunderlandMyStuff, step by step.)
namespace WunderlandInstalled
    {
    // KErrNone if a package with this UID is installed, with aVersion set to its
    // version as "%d.%02d(%d)" (major.minor(build), e.g. "2.09(0)");
    // KErrNotFound if it isn't. Any other error (registry unavailable, leave) is
    // returned. Never leaves. aVersion: at least KMaxVersionText long.
    TInt Find(TUint32 aUid, TDes& aVersion);

    // A package version as Find() writes it; aText: at least KMaxVersionText long.
    void FormatVersion(const TVersion& aVersion, TDes& aText);

    // ETrue if an application is registered under this UID. EFalse on any error.
    TBool CanOpen(TUint32 aUid);

    // Brings the application to the foreground if it's running, otherwise starts
    // it. Leaves KErrNotFound if there's no application with this UID.
    void OpenL(TUint32 aUid);
    }

#endif // __WUNDERLANDINSTALLED_H__
