// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDSISREGISTRY_H__
#define __WUNDERLANDSISREGISTRY_H__

#include <e32std.h>

// The part of the SIS registry client API (sisregistryclient.dll) that we call.
//
// The S60 3rd Edition (9.1) SDK ships neither the Swi headers nor an ARMV5
// sisregistryclient.dso. The real headers are in the Symbian^3 SDK
// (epoc32\include\platform\mw\swi\sisregistrysession.h, sisregistryentry.h), but
// they pull in USIF / sispackagetrust.h, which the 9.1 SDK doesn't have. So we
// declare only these functions, with the exact namespace, classes and
// signatures, so the mangled names match the exports in lib\sisregistryclient.dso
// (copied from the Symbian^3 SDK; build.bat puts it into the 9.1 SDK).
//
// Ordinals in that dso (frozen-and-appended, so the same on 9.1-9.4):
//   38  RSisRegistryEntry::Open(RSisRegistrySession&, TUid)
//   41  RSisRegistryEntry::Close()
//   49  RSisRegistryEntry::VersionL()
//   71  RSisRegistrySession::IsInstalledL(TUid)
//   74  RSisRegistrySession::InstalledUidsL(RArray<TUid>&)   (in the first freeze, so on 9.1 too)
//       needs ReadUserData (KErrPermissionDenied without)
//   77  RSisRegistrySession::Connect()
//  152  RSisRegistryEntry::TrustTimeStampL() const   (not declared here: a phone without it
//       couldn't start the app; CWunderlandMyStuff looks it up at run time)
//
// Only InstalledUidsL needs a capability. RSisRegistrySession has no data members of its
// own and doesn't override Close(): RSessionBase::Close() closes it.
namespace Swi
    {
    class RSisRegistrySession : public RSessionBase
        {
    public:
        IMPORT_C TInt Connect();
        // ETrue if a package with this UID is installed.
        IMPORT_C TBool IsInstalledL(TUid aUid);
        // The UIDs of every installed package (aUids is emptied first).
        IMPORT_C void InstalledUidsL(RArray<TUid>& aUids);
        };

    class RSisRegistryEntry : public RSubSessionBase
        {
    public:
        // Opens the installed package with this UID.
        IMPORT_C TInt Open(RSisRegistrySession& aSession, TUid aUid);
        IMPORT_C void Close();
        IMPORT_C TVersion VersionL();
        };
    }

#endif // __WUNDERLANDSISREGISTRY_H__
