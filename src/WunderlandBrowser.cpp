// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <apgcli.h>
#include <apgtask.h>
#include <coemain.h>
#include "WunderlandBrowser.h"

namespace
    {
    const TUid KUidBrowser = { 0x10008D39 };   // S60 Web browser
    // The browser's parameter: "4 <url>" opens that URL
    _LIT(KUrlPrefix, "4 ");
    }

void WunderlandBrowser::OpenUrlL(const TDesC& aUrl)
    {
    HBufC* param = HBufC::NewLC(KUrlPrefix().Length() + aUrl.Length());
    TPtr ptr(param->Des());
    ptr.Copy(KUrlPrefix);
    ptr.Append(aUrl);

    TApaTaskList tasks(CCoeEnv::Static()->WsSession());
    TApaTask task(tasks.FindApp(KUidBrowser));
    if (task.Exists())
        {
        // Starting it again would only bring it forward on its own page.
        // The message is 8-bit; a URL from the API is ASCII.
        HBufC8* param8 = HBufC8::NewLC(param->Length());
        param8->Des().Copy(*param);
        User::LeaveIfError(task.SendMessage(TUid::Uid(0), *param8));   // the UID is unused
        CleanupStack::PopAndDestroy(param8);
        task.BringToForeground();
        }
    else
        {
        RApaLsSession ls;
        User::LeaveIfError(ls.Connect());
        CleanupClosePushL(ls);
        TThreadId thread;
        User::LeaveIfError(ls.StartDocument(*param, KUidBrowser, thread));
        CleanupStack::PopAndDestroy(&ls);
        }
    CleanupStack::PopAndDestroy(param);
    }
