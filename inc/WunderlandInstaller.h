// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDINSTALLER_H__
#define __WUNDERLANDINSTALLER_H__

#include <e32base.h>
#include <f32file.h>
#include <aknserverapp.h>
#include "WunderlandDownloader.h"
#include "WunderlandSwInst.h"

class CDocumentHandler;

class MWunderlandInstallerObserver
    {
public:
    // The download has an answer from the server (aReceived 0) or more of
    // its data: aReceived bytes of aTotal (KErrNotFound: the server didn't
    // say). Until the first call it is still starting. Called from the HTTP
    // callback: must not start or cancel an install.
    virtual void HandleInstallProgress(TInt aReceived, TInt aTotal) = 0;
    // The download is complete; the install starts right after this.
    virtual void HandleInstallDownloaded() = 0;
    // An install that StartL() began is over: the installer closed, or the
    // download failed or was cancelled. What's installed may have changed.
    virtual void HandleInstallDoneL() = 0;
    };

// Download, then install: fetches a store file into the app's private
// folder on the chosen drive in the background (the observer shows the
// progress; CancelDownload() stops it), then installs it.
// The drive is the "Install to" setting (WunderlandSettings); when that's
// "Ask every time" or the drive isn't in the phone now, a list of the
// drives asks. When the file's size is known and the drive has less than
// twice that free, the user is asked to choose another drive.
// A SIS is installed silently (RSWInstSilentLauncher, needs TrustedUI): no
// questions, onto that drive, unsigned packages and their
// capabilities allowed; a note says when it's installed. If that can't start or fails, or for any other
// file, it's opened with the system's handler for it, embedded
// (CDocumentHandler): the software installer, which asks the user its usual
// questions. The file is deleted once the install is over. One at a time.
// Save only (StartL's aSaveOnly): no install; the finished file is moved
// to download\ (C:\Data\download\, E:\download\) (replacing one of the same name) and a note says
// where it is. The space check then wants only the file's size free.
// Errors are shown in notes; the observer is told in every case.
class CWunderlandInstaller : public CActive,
                             public MWunderlandDownloadObserver,
                             public MAknServerAppExitObserver
    {
public:
    static CWunderlandInstaller* NewL(MWunderlandInstallerObserver& aObserver);
    ~CWunderlandInstaller();

    // aUrl: the file (redirects are followed). aFileName: the name to save
    // it under, without a path; its extension helps the phone recognise it.
    // aExternal: hosted on another site, so the user is asked first (it
    // may need a TLS the phone doesn't have). aSize: the file's size in
    // bytes (download.size), KErrNotFound if unknown: no space check then.
    // aSaveOnly: keep the file in download\ (C:\Data\download\, E:\download\) instead of installing it.
    // aTitle: the item's name, for the "installed" note (copied).
    // Returns EFalse if the user said no to any question (nothing started,
    // the observer isn't called). Leaves KErrInUse while an install runs.
    TBool StartL(const TDesC& aUrl, const TDesC& aFileName, TBool aExternal, TInt aSize,
                 TBool aSaveOnly, const TDesC& aTitle);
    TBool IsBusy() const;
    // Stops a running download and deletes its file; the observer gets
    // HandleInstallDoneL() before this returns. Nothing once the installer is open.
    void CancelDownload();

private: // from CActive: the silent install
    void RunL();
    void DoCancel();
    TInt RunError(TInt aError);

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
        ESilent,         // the silent install runs
        EInstalling      // the installer is open
        };

    CWunderlandInstaller(MWunderlandInstallerObserver& aObserver);
    void ConstructL();

    // The drive for this download: the setting, or asked. EFalse: cancelled.
    // aNeeded: bytes it should have free (<= 0: not checked).
    TBool ChooseDriveL(TInt64 aNeeded, TChar& aDrive);
    void DeleteLeftoversL();      // in downloads\ on every drive

    void InstallL();
    void SaveL();                 // a save-only download into download\ (C:\Data\download\, E:\download\) (moved there)
    void ShowSavedL(const TDesC& aPath);
    void ShowInstalledL();        // after a silent install
    TBool StartSilent();          // EFalse: not a SIS, or the launcher can't start
    void OpenInstallerL();        // the installer with its questions
    void CloseLauncher();
    void Finish(TInt aError);     // shows aError, deletes the file, tells the observer
    void ShowErrorL(TInt aError);
    void DeleteFile();

private:
    MWunderlandInstallerObserver& iObserver;
    TState iState;
    CWunderlandDownloader* iDownloader;   // owned
    CDocumentHandler* iDocHandler;        // owned
    SwiUI::RSWInstSilentLauncher iLauncher;
    TBool iLauncherOpen;
    SwiUI::TInstallOptionsPckg iOptions;  // the silent install's answers
    TPtrC8 iOptionsSent;                  // the part of iOptions that's sent
    RFs iFs;
    RFile iFile;                          // the file given to the installer
    TBool iFileOpen;
    TFileName iPath;                      // the download's file; empty: none
    HBufC* iTitle;                        // owned; the item's name, set by StartL
    TBool iSaveOnly;                      // this download is kept, not installed
    };

#endif // __WUNDERLANDINSTALLER_H__
