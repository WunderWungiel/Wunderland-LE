// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <aknserverapp.h>
#include <apacmdln.h>
#include <apgcli.h>
#include <apgtask.h>
#include <implementationproxy.h>
#include <w32std.h>
#include "WunderlandSchemeHandler.h"

namespace
    {
    const TUid KUidWunderlandApp = { 0xE4F76EAD };
    _LIT(KWunderlandExe, "WunderlandLE_0xE4F76EAD.exe");
    }

CWunderlandSchemeHandler* CWunderlandSchemeHandler::NewL(TAny* aUrl)
    {
    CWunderlandSchemeHandler* self = new (ELeave) CWunderlandSchemeHandler;
    CleanupStack::PushL(self);
    self->ConstructL(*static_cast<const TDesC*>(aUrl));
    CleanupStack::Pop(self);
    return self;
    }

void CWunderlandSchemeHandler::ConstructL(const TDesC& aUrl)
    {
    iUrl = HBufC8::NewL(aUrl.Length());
    iUrl->Des().Copy(aUrl);   // a valid link is ASCII; the app checks it
    iDone = new (ELeave) CAsyncCallBack(TCallBack(CWunderlandSchemeHandler::DoneCallBack, this),
                                        CActive::EPriorityStandard);
    }

CWunderlandSchemeHandler::~CWunderlandSchemeHandler()
    {
    delete iDone;
    delete iUrl;
    }

void CWunderlandSchemeHandler::HandleUrlEmbeddedL()
    {
    PassOnL();
    iDone->CallBack();   // later: the caller may delete this object when told
    }

void CWunderlandSchemeHandler::HandleUrlStandaloneL()
    {
    PassOnL();
    }

void CWunderlandSchemeHandler::Observer(MAknServerAppExitObserver* aSchemeDoc)
    {
    iSchemeDoc = aSchemeDoc;
    }

TInt CWunderlandSchemeHandler::DoneCallBack(TAny* aSelf)
    {
    CWunderlandSchemeHandler* self = static_cast<CWunderlandSchemeHandler*>(aSelf);
    MAknServerAppExitObserver* doc = self->iSchemeDoc;
    self->iSchemeDoc = NULL;
    if (doc)
        {
        doc->HandleServerAppExit(KErrNone);   // self may be deleted now
        }
    return KErrNone;
    }

void CWunderlandSchemeHandler::PassOnL()
    {
    RWsSession ws;   // the caller may have no CCoeEnv
    User::LeaveIfError(ws.Connect());
    CleanupClosePushL(ws);
    TApaTaskList tasks(ws);
    TApaTask task(tasks.FindApp(KUidWunderlandApp));
    if (task.Exists())
        {
        // Needs the caller's SwEvent; without it the app only comes forward
        task.SendMessage(TUid::Uid(0), *iUrl);
        task.BringToForeground();
        }
    else
        {
        RApaLsSession ls;
        User::LeaveIfError(ls.Connect());
        CleanupClosePushL(ls);
        CApaCommandLine* cmd = CApaCommandLine::NewLC();
        cmd->SetExecutableNameL(KWunderlandExe);
        cmd->SetCommandL(EApaCommandRun);
        cmd->SetTailEndL(*iUrl);
        User::LeaveIfError(ls.StartApp(*cmd));
        CleanupStack::PopAndDestroy(cmd);
        CleanupStack::PopAndDestroy(&ls);
        }
    CleanupStack::PopAndDestroy(&ws);
    }

const TImplementationProxy KImplementationTable[] =
    {
    IMPLEMENTATION_PROXY_ENTRY(0xE4F76EAF, CWunderlandSchemeHandler::NewL)
    };

EXPORT_C const TImplementationProxy* ImplementationGroupProxy(TInt& aTableCount)
    {
    aTableCount = sizeof(KImplementationTable) / sizeof(TImplementationProxy);
    return KImplementationTable;
    }
