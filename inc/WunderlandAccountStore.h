// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDACCOUNTSTORE_H__
#define __WUNDERLANDACCOUNTSTORE_H__

#include <e32base.h>

class RFs;

const TInt KWunderlandMaxToken = 256;      // tokens are ~43 characters
const TInt KWunderlandMaxAccountName = 64;  // the username shown on the Account tab

// The signed-in account between runs: the token from POST /auth/token and
// the username to show until GET /me answers. One file in the app's private
// folder on C: (C:\private\E4F76EAD\account.dat), which no other app can
// read; never on a memory card, which a PC could read. Load() deletes the
// copy earlier versions kept on the install drive.
namespace WunderlandAccountStore
    {
    // KErrNotFound if nobody is signed in; KErrCorrupt for a damaged file
    // (which the caller should Forget()).
    TInt Load(RFs& aFs, TDes& aToken, TDes& aUsername);
    void SaveL(RFs& aFs, const TDesC& aToken, const TDesC& aUsername);
    void Forget(RFs& aFs);   // nothing there is fine
    }

#endif // __WUNDERLANDACCOUNTSTORE_H__
