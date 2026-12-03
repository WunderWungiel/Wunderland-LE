#ifndef __WUNDERLANDINSTALLER_H__
#define __WUNDERLANDINSTALLER_H__

#include <e32base.h>
#include <f32file.h>
#include <aknprogressdialog.h>
#include <aknserverapp.h>
#include "WunderlandDownloader.h"

class CDocumentHandler;
class CEikProgressInfo;

class MWunderlandInstallerObserver
    {
public:
    // An install that StartL() began is over: the installer closed, or the
    // download failed or was cancelled. What's installed may have changed.
    virtual void HandleInstallDoneL() = 0;
    };

// Download, then install: fetches a store file into the app's private
// folder with a progress note (Cancel stops it), then opens it with the
// system's handler for it, embedded (CDocumentHandler): the software
// installer for a SIS, which asks the user its usual questions. The file is
// deleted once the installer closes.
// A silent install isn't possible: it needs TrustedUI, which an unsigned
// package can't have.
// Errors are shown in notes; the observer is told in every case.
class CWunderlandInstaller : public CBase,
                             public MWunderlandDownloadObserver,
                             public MProgressDialogCallback,
                             public MAknServerAppExitObserver
    {
public:
    static CWunderlandInstaller* NewL(MWunderlandInstallerObserver& aObserver);
    ~CWunderlandInstaller();

    // aUrl: the file (redirects are followed). aFileName: the name to save
    // it under, without a path; its extension helps the phone recognise it.
    // aTitle: shown in the note. aSize: the expected size in bytes, or
    // KErrNotFound. aExternal: hosted on another site, so the user is asked
    // first (it may need a TLS the phone doesn't have).
    // Returns EFalse if the user said no to that question (nothing started,
    // the observer isn't called). Leaves KErrInUse while an install runs.
    TBool StartL(const TDesC& aUrl, const TDesC& aFileName, const TDesC& aTitle,
                 TInt aSize, TBool aExternal);
    TBool IsBusy() const;

private: // from MWunderlandDownloadObserver
    void HandleDownloadProgress(TInt aReceived, TInt aTotal);
    void HandleDownloadFinishedL(TInt aError);

private: // from MProgressDialogCallback
    void DialogDismissedL(TInt aButtonId);

private: // from MAknServerAppExitObserver
    void HandleServerAppExit(TInt aReason);

private:
    enum TState
        {
        EIdle,
        EDownloading,    // the note is up
        EDownloaded,     // the download ended; waiting for the note to close
        EInstalling      // the installer is open
        };

    CWunderlandInstaller(MWunderlandInstallerObserver& aObserver);
    void ConstructL();

    void ShowNoteL(const TDesC& aTitle, TInt aSize);
    static TInt AfterDownloadCallBack(TAny* aSelf);
    void AfterDownloadL();        // installs, or reports the download's error
    void InstallL();
    void Finish(TInt aError);     // shows aError, deletes the file, tells the observer
    void ShowErrorL(TInt aError);
    void DeleteFile();

private:
    MWunderlandInstallerObserver& iObserver;
    TState iState;
    CWunderlandDownloader* iDownloader;   // owned
    CDocumentHandler* iDocHandler;        // owned
    CAknProgressDialog* iNote;            // owned while up; NULLed by the dialog when it goes
    CEikProgressInfo* iProgress;          // not owned; iNote's bar
    TInt iFinalValue;                     // of iProgress
    CAsyncCallBack* iAfterDownload;       // owned; AfterDownloadL out of the dialog's callback
    TInt iDownloadError;
    RFs iFs;
    RFile iFile;                          // the file given to the installer
    TBool iFileOpen;
    TFileName iFolder;                    // where downloads go: <drive>:\private\E4F76EAD\downloads\ (ends with \)
    TFileName iPath;                      // the download's file; empty: none
    };

#endif // __WUNDERLANDINSTALLER_H__
