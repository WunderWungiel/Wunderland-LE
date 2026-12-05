#ifndef __WUNDERLANDINSTALLER_H__
#define __WUNDERLANDINSTALLER_H__

#include <e32base.h>
#include <f32file.h>
#include <aknserverapp.h>
#include "WunderlandDownloader.h"

class CDocumentHandler;

class MWunderlandInstallerObserver
    {
public:
    // The download has an answer from the server (aReceived 0) or more of
    // its data: aReceived bytes of aTotal (KErrNotFound: the server didn't
    // say). Until the first call it is still starting. Called from the HTTP
    // callback: must not start or cancel an install.
    virtual void HandleInstallProgress(TInt aReceived, TInt aTotal) = 0;
    // The download is complete; the installer opens right after this.
    virtual void HandleInstallDownloaded() = 0;
    // An install that StartL() began is over: the installer closed, or the
    // download failed or was cancelled. What's installed may have changed.
    virtual void HandleInstallDoneL() = 0;
    };

// Download, then install: fetches a store file into the app's private
// folder in the background (the observer shows the progress;
// CancelDownload() stops it), then opens it with the system's handler for
// it, embedded (CDocumentHandler): the software installer for a SIS, which
// asks the user its usual questions. The file is deleted once the
// installer closes. One install at a time.
// Errors are shown in notes; the observer is told in every case.
class CWunderlandInstaller : public CBase,
                             public MWunderlandDownloadObserver,
                             public MAknServerAppExitObserver
    {
public:
    static CWunderlandInstaller* NewL(MWunderlandInstallerObserver& aObserver);
    ~CWunderlandInstaller();

    // aUrl: the file (redirects are followed). aFileName: the name to save
    // it under, without a path; its extension helps the phone recognise it.
    // aExternal: hosted on another site, so the user is asked first (it
    // may need a TLS the phone doesn't have).
    // Returns EFalse if the user said no to that question (nothing started,
    // the observer isn't called). Leaves KErrInUse while an install runs.
    TBool StartL(const TDesC& aUrl, const TDesC& aFileName, TBool aExternal);
    TBool IsBusy() const;
    // Stops a running download and deletes its file; the observer gets
    // HandleInstallDoneL() before this returns. Nothing once the installer is open.
    void CancelDownload();

private: // from MWunderlandDownloadObserver
    void HandleDownloadProgress(TInt aReceived, TInt aTotal);
    void HandleDownloadFinishedL(TInt aError);

private: // from MAknServerAppExitObserver
    void HandleServerAppExit(TInt aReason);

private:
    enum TState
        {
        EIdle,
        EDownloading,
        EInstalling      // the installer is open
        };

    CWunderlandInstaller(MWunderlandInstallerObserver& aObserver);
    void ConstructL();

    void InstallL();
    void Finish(TInt aError);     // shows aError, deletes the file, tells the observer
    void ShowErrorL(TInt aError);
    void DeleteFile();

private:
    MWunderlandInstallerObserver& iObserver;
    TState iState;
    CWunderlandDownloader* iDownloader;   // owned
    CDocumentHandler* iDocHandler;        // owned
    RFs iFs;
    RFile iFile;                          // the file given to the installer
    TBool iFileOpen;
    TFileName iFolder;                    // where downloads go: <drive>:\private\E4F76EAD\downloads\ (ends with \)
    TFileName iPath;                      // the download's file; empty: none
    };

#endif // __WUNDERLANDINSTALLER_H__
