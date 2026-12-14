// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <es_enum.h>
#include <http.h>
#include <uri8.h>
#include <utf.h>
#include "WunderlandApiClient.h"   // KWunderlandUserAgent
#include "WunderlandDownloader.h"

namespace
    {
    _LIT8(KAcceptAny, "*/*");
    const TInt KInitialUrlSize = 256;
    }

CWunderlandDownloader* CWunderlandDownloader::NewL(MWunderlandDownloadObserver& aObserver)
    {
    CWunderlandDownloader* self = new (ELeave) CWunderlandDownloader(aObserver);
    CleanupStack::PushL(self);
    self->ConstructL();
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandDownloader::CWunderlandDownloader(MWunderlandDownloadObserver& aObserver)
    : CActive(EPriorityStandard), iObserver(aObserver), iState(EIdle), iTotal(KErrNotFound)
    {
    CActiveScheduler::Add(this);
    }

void CWunderlandDownloader::ConstructL()
    {
    User::LeaveIfError(iFs.Connect());
    iUrl.CreateL(KInitialUrlSize);
    }

CWunderlandDownloader::~CWunderlandDownloader()
    {
    Cancel();
    CloseTransaction();
    if (iSessionOpen)
        {
        iSession.Close();
        }
    iConnection.Close();
    iSocketServ.Close();
    CloseFile(iState != EIdle);   // a partial file isn't kept
    iFs.Close();
    iUrl.Close();
    }

TBool CWunderlandDownloader::IsBusy() const
    {
    return iState != EIdle;
    }

void CWunderlandDownloader::StartL(const TDesC& aUrl, const TDesC& aFileName)
    {
    if (IsBusy())
        {
        User::Leave(KErrInUse);
        }
    if (aUrl.Length() == 0 || aFileName.Length() == 0 || aFileName.Length() > iFileName.MaxLength())
        {
        User::Leave(KErrArgument);
        }

    // The URLs are ASCII; UTF-8 keeps anything else intact.
    HBufC8* url = CnvUtfConverter::ConvertFromUnicodeToUtf8L(aUrl);
    iUrl.Zero();
    if (url->Length() > iUrl.MaxLength())
        {
        CleanupStack::PushL(url);
        iUrl.ReAllocL(url->Length());
        CleanupStack::Pop(url);
        }
    iUrl.Copy(*url);
    delete url;

    TParsePtrC parse(aFileName);
    TInt err = iFs.MkDirAll(parse.DriveAndPath());
    if (err != KErrNone && err != KErrAlreadyExists)
        {
        User::Leave(err);
        }
    User::LeaveIfError(iFile.Replace(iFs, aFileName, EFileWrite | EFileShareExclusive));
    iFileOpen = ETrue;
    iFileName.Copy(aFileName);

    iHttpStatus = 0;
    iResponseComplete = EFalse;
    iReceived = 0;
    iTotal = KErrNotFound;
    iError = KErrNone;

    TRAP(err, BeginL());
    if (err != KErrNone)
        {
        CloseTransaction();
        if (!iConnected)
            {
            ResetConnection();
            }
        iState = EIdle;
        CloseFile(ETrue);
        User::Leave(err);
        }
    }

void CWunderlandDownloader::CancelDownload()
    {
    switch (iState)
        {
        case EConnecting:
        case ECompleting:
            Cancel();
            break;
        case ETransaction:
            CloseTransaction();   // closing a transaction cancels it
            break;
        default:
            return;
        }
    iState = EIdle;
    if (iResetPending)
        {
        ResetConnection();
        }
    CloseFile(ETrue);
    }

// ---------------------------------------------------------------------------
// Connection and transaction
// ---------------------------------------------------------------------------

void CWunderlandDownloader::BeginL()
    {
    if (!iSessionOpen)
        {
        iSession.OpenL();
        iSessionOpen = ETrue;
        }
    if (iConnected || ConnectL())
        {
        SubmitL();
        }
    // else RunL submits once the connection is up
    }

TBool CWunderlandDownloader::ConnectL()
    {
    iConnection.Close();
    iSocketServ.Close();
    User::LeaveIfError(iSocketServ.Connect());
    User::LeaveIfError(iConnection.Open(iSocketServ));

    // Join a connection that is already up: no access point query.
    TUint count = 0;
    if (iConnection.EnumerateConnections(count) == KErrNone && count > 0)
        {
        TConnectionInfoBuf info;
        if (iConnection.GetConnectionInfo(1, info) == KErrNone
            && iConnection.Attach(info, RConnection::EAttachTypeNormal) == KErrNone)
            {
            UseConnectionL();
            return ETrue;
            }
        // A fresh handle for Start(), whatever the failed attach left behind
        iConnection.Close();
        User::LeaveIfError(iConnection.Open(iSocketServ));
        }

    iConnection.Start(iStatus);   // default preferences: the system's AP choice or prompt
    SetActive();
    iState = EConnecting;
    return EFalse;
    }

void CWunderlandDownloader::UseConnectionL()
    {
    RStringPool pool = iSession.StringPool();
    RHTTPConnectionInfo info = iSession.ConnectionInfo();
    info.SetPropertyL(pool.StringF(HTTP::EHttpSocketServ, RHTTPSession::GetTable()),
                      THTTPHdrVal(iSocketServ.Handle()));
    info.SetPropertyL(pool.StringF(HTTP::EHttpSocketConnection, RHTTPSession::GetTable()),
                      THTTPHdrVal(reinterpret_cast<TInt>(&iConnection)));
    iConnected = ETrue;
    }

void CWunderlandDownloader::SubmitL()
    {
    TUriParser8 uri;
    User::LeaveIfError(uri.Parse(iUrl));

    RStringPool pool = iSession.StringPool();
    iTransaction = iSession.OpenTransactionL(uri, *this,
                                             pool.StringF(HTTP::EGET, RHTTPSession::GetTable()));
    iTransactionOpen = ETrue;

    RHTTPHeaders headers = iTransaction.Request().GetHeaderCollection();
    RStringF agent = pool.OpenFStringL(KWunderlandUserAgent);
    CleanupClosePushL(agent);
    headers.SetFieldL(pool.StringF(HTTP::EUserAgent, RHTTPSession::GetTable()), THTTPHdrVal(agent));
    CleanupStack::PopAndDestroy(&agent);
    RStringF accept = pool.OpenFStringL(KAcceptAny);
    CleanupClosePushL(accept);
    headers.SetFieldL(pool.StringF(HTTP::EAccept, RHTTPSession::GetTable()), THTTPHdrVal(accept));
    CleanupStack::PopAndDestroy(&accept);

    iTransaction.SubmitL();
    iState = ETransaction;
    }

void CWunderlandDownloader::CloseTransaction()
    {
    if (iTransactionOpen)
        {
        iTransaction.Close();
        iTransactionOpen = EFalse;
        }
    }

void CWunderlandDownloader::CloseFile(TBool aDelete)
    {
    if (iFileOpen)
        {
        iFile.Close();
        iFileOpen = EFalse;
        if (aDelete)
            {
            iFs.Delete(iFileName);
            }
        }
    }

void CWunderlandDownloader::Finish(TInt aError)
    {
    if (iState != ETransaction)
        {
        return;   // already finished
        }
    CloseTransaction();
    iError = aError;
    // A transport failure may mean the connection is gone: start afresh next
    // time. Not from inside the session's own callback, though.
    if (aError != KErrNone && !iResponseComplete && aError != KErrDiskFull && aError != KErrNoMemory)
        {
        iResetPending = ETrue;
        }
    // Report from RunL, outside the HTTP callback, so the observer may start
    // a new download or delete us.
    iState = ECompleting;
    iStatus = KRequestPending;
    SetActive();
    TRequestStatus* status = &iStatus;
    User::RequestComplete(status, KErrNone);
    }

void CWunderlandDownloader::ResetConnection()
    {
    iResetPending = EFalse;
    CloseTransaction();
    if (iSessionOpen)
        {
        iSession.Close();
        iSessionOpen = EFalse;   // reopened by the next StartL()
        }
    iConnection.Close();
    iSocketServ.Close();
    iConnected = EFalse;
    }

TBool CWunderlandDownloader::Success() const
    {
    return iHttpStatus >= 200 && iHttpStatus < 300;
    }

void CWunderlandDownloader::NotifyObserver(TInt aError)
    {
    // Nothing of ours may be touched after this call: it may delete us.
    TRAP_IGNORE(iObserver.HandleDownloadFinishedL(aError));
    }

// ---------------------------------------------------------------------------
// CActive
// ---------------------------------------------------------------------------

void CWunderlandDownloader::RunL()
    {
    switch (iState)
        {
        case EConnecting:
            if (iStatus.Int() != KErrNone)
                {
                const TInt err = iStatus.Int();
                ResetConnection();
                iState = EIdle;
                CloseFile(ETrue);
                NotifyObserver(err);
                return;   // the observer may have deleted us
                }
            UseConnectionL();   // a leave goes to RunError
            SubmitL();
            break;

        case ECompleting:
            {
            if (iResetPending)
                {
                ResetConnection();
                }
            TInt err = iError;
            if (err == KErrNone)
                {
                if (!Success())
                    {
                    err = (iHttpStatus == 404) ? KErrNotFound : KErrGeneral;
                    }
                else if (iTotal >= 0 && iReceived != iTotal)
                    {
                    err = KErrCorrupt;   // cut short
                    }
                else
                    {
                    err = iFile.Flush();
                    }
                }
            CloseFile(err != KErrNone);
            iState = EIdle;
            NotifyObserver(err);
            return;   // the observer may have deleted us
            }

        default:
            break;
        }
    }

void CWunderlandDownloader::DoCancel()
    {
    if (iState == EConnecting)
        {
        // RConnection has no CancelStart(); closing it completes the request.
        iConnection.Close();
        iSocketServ.Close();
        iConnected = EFalse;
        }
    // ECompleting: the request is already complete; nothing to cancel.
    }

TInt CWunderlandDownloader::RunError(TInt aError)
    {
    // Only the EConnecting branch of RunL can leave: setting up the session
    // or submitting the transaction failed.
    CloseTransaction();
    if (!iConnected)
        {
        ResetConnection();
        }
    iState = EIdle;
    CloseFile(ETrue);
    NotifyObserver(aError);
    return KErrNone;
    }

// ---------------------------------------------------------------------------
// MHTTPTransactionCallback
// ---------------------------------------------------------------------------

void CWunderlandDownloader::MHFRunL(RHTTPTransaction aTransaction, const THTTPEvent& aEvent)
    {
    switch (aEvent.iStatus)
        {
        case THTTPEvent::EGotResponseHeaders:
            {
            // The redirect filter takes the 302 itself; this is the final response.
            iHttpStatus = aTransaction.Response().StatusCode();
            if (!Success())
                {
                break;
                }
            iReceived = 0;
            iTotal = KErrNotFound;
            User::LeaveIfError(iFile.SetSize(0));   // a leave goes to MHFRunError
            RStringPool pool = iSession.StringPool();
            THTTPHdrVal length;
            if (aTransaction.Response().GetHeaderCollection().GetField(
                    pool.StringF(HTTP::EContentLength, RHTTPSession::GetTable()), 0, length) == KErrNone
                && length.Type() == THTTPHdrVal::KTIntVal && length.Int() >= 0)
                {
                iTotal = length.Int();
                }
            iObserver.HandleDownloadProgress(iReceived, iTotal);
            break;
            }

        case THTTPEvent::EGotResponseBodyData:
            {
            MHTTPDataSupplier* body = aTransaction.Response().Body();
            TPtrC8 part;
            body->GetNextDataPart(part);
            TInt err = KErrNone;
            if (Success())   // an error page's body is dropped
                {
                err = iFile.Write(part);
                if (err == KErrNone)
                    {
                    iReceived += part.Length();
                    }
                }
            body->ReleaseData();
            if (err != KErrNone)
                {
                Finish(err);
                }
            else if (Success())
                {
                iObserver.HandleDownloadProgress(iReceived, iTotal);
                }
            break;
            }

        case THTTPEvent::EResponseComplete:
            iResponseComplete = ETrue;
            break;

        case THTTPEvent::ESucceeded:
            Finish(KErrNone);
            break;

        case THTTPEvent::EFailed:
            // After a complete response, judge by the HTTP status. A missing
            // or cut-off response is a transport failure.
            Finish(iResponseComplete ? KErrNone : KErrCouldNotConnect);
            break;

        default:
            if (aEvent.iStatus < 0)
                {
                Finish(aEvent.iStatus);   // an error code from the stack
                }
            break;   // redirects and other progress events
        }
    }

TInt CWunderlandDownloader::MHFRunError(TInt aError, RHTTPTransaction /*aTransaction*/,
                                        const THTTPEvent& /*aEvent*/)
    {
    Finish(aError);
    return KErrNone;
    }
