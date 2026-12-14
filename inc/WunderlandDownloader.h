// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDDOWNLOADER_H__
#define __WUNDERLANDDOWNLOADER_H__

#include <e32base.h>
#include <es_sock.h>
#include <f32file.h>
#include <http/rhttpsession.h>
#include <http/rhttptransaction.h>
#include <http/mhttptransactioncallback.h>

class MWunderlandDownloadObserver
    {
public:
    // Bytes written so far and the expected total (KErrNotFound: unknown).
    // Called from the HTTP callback: must not start or cancel a download.
    virtual void HandleDownloadProgress(TInt aReceived, TInt aTotal) = 0;
    // Once per StartL(), but not after CancelDownload(). Always
    // asynchronous. KErrNone: the file is complete and closed; otherwise it
    // has been deleted. Errors: transport errors from the HTTP stack, file
    // errors (KErrDiskFull, ...), KErrNotFound for HTTP 404, KErrGeneral for
    // any other non-2xx status. The observer may start the next download or
    // delete the downloader from here. A leave is ignored.
    virtual void HandleDownloadFinishedL(TInt aError) = 0;
    };

// Downloads one URL at a time straight into a file, for files too big to
// keep in memory (SIS packages). Redirects are followed (the HTTP stack's
// redirect filter), so the store's GET /content/{id}/download works as is.
//
// It has its own HTTP session, so it doesn't hold up the API client. Its
// network connection attaches to one that is already up (the API client's),
// so the user isn't asked for an access point again; only if none is up
// does it start one (with the system's access point choice). The connection
// is kept for the next download until the downloader is deleted.
//
// Needs the NetworkServices capability.
class CWunderlandDownloader : public CActive, public MHTTPTransactionCallback
    {
public:
    static CWunderlandDownloader* NewL(MWunderlandDownloadObserver& aObserver);
    ~CWunderlandDownloader();

    // GET aUrl into aFileName (a full path). The file is replaced and its
    // folder made if needed. Leaves KErrInUse while a download runs, and
    // with any error creating the file or starting the request (then nothing
    // is reported to the observer).
    void StartL(const TDesC& aUrl, const TDesC& aFileName);
    // Stops the download and deletes the partial file; the observer isn't called.
    void CancelDownload();
    TBool IsBusy() const;

private: // from CActive
    void RunL();
    void DoCancel();
    TInt RunError(TInt aError);

private: // from MHTTPTransactionCallback
    void MHFRunL(RHTTPTransaction aTransaction, const THTTPEvent& aEvent);
    TInt MHFRunError(TInt aError, RHTTPTransaction aTransaction, const THTTPEvent& aEvent);

private:
    enum TState
        {
        EIdle,
        EConnecting,     // RConnection::Start pending
        ETransaction,    // HTTP transaction running
        ECompleting      // finished; RunL reports to the observer
        };

    CWunderlandDownloader(MWunderlandDownloadObserver& aObserver);
    void ConstructL();

    void BeginL();               // opens the session, connects or submits
    // ETrue: attached to a running connection (no wait); EFalse: a new one
    // is starting and RunL goes on once it's up.
    TBool ConnectL();
    void UseConnectionL();       // gives iConnection to the HTTP session
    void SubmitL();
    void Finish(TInt aError);    // ends the transaction, reports from RunL
    void CloseTransaction();
    void CloseFile(TBool aDelete);
    void ResetConnection();      // drops session and connection after a transport error
    void NotifyObserver(TInt aError);   // iState must already be EIdle
    TBool Success() const;       // a 2xx status arrived

private:
    MWunderlandDownloadObserver& iObserver;
    TState iState;
    RFs iFs;
    RFile iFile;
    TBool iFileOpen;
    TFileName iFileName;
    RBuf8 iUrl;

    RSocketServ iSocketServ;
    RConnection iConnection;
    TBool iConnected;            // iConnection is up and given to iSession
    RHTTPSession iSession;
    TBool iSessionOpen;
    RHTTPTransaction iTransaction;
    TBool iTransactionOpen;
    TBool iResetPending;         // ResetConnection() once out of the HTTP callback

    TInt iHttpStatus;
    TBool iResponseComplete;     // EResponseComplete seen: the body is whole
    TInt iReceived;
    TInt iTotal;                 // Content-Length; KErrNotFound: unknown
    TInt iError;                 // result of the transaction
    };

#endif // __WUNDERLANDDOWNLOADER_H__
