#include <aknnotewrappers.h>
#include <aknquerydialog.h>
#include <apmstd.h>
#include <avkon.hrh>
#include <documenthandler.h>
#include <eikenv.h>
#include "WunderlandInstaller.h"
#include "WunderlandLE_0xE4F76EAD.rsg"

namespace
    {
    _LIT(KDownloadFolder, "downloads\\");
    _LIT(KAllFiles, "*");
    _LIT(KExternalQuery, "This file is on another site and may fail to download. Download anyway?");
    _LIT(KDownloadFailed, "Download failed");
    _LIT(KDownloadNotFound, "The file isn't on the server");
    _LIT(KCantOpen, "The phone can't open this file");
    _LIT(KSisExtension, ".sis");
    _LIT(KSisxExtension, ".sisx");
    // Until silent installs are proven on the test phones: says why the
    // installer with questions opens instead
    _LIT(KSilentFailed, "Silent install failed (%d)");
    const TInt KMaxSilentFailed = 40;

    TBool EndsWith(const TDesC& aText, const TDesC& aEnd)
        {
        return aText.Length() >= aEnd.Length()
            && aText.Right(aEnd.Length()).CompareF(aEnd) == 0;
        }
    }

CWunderlandInstaller* CWunderlandInstaller::NewL(MWunderlandInstallerObserver& aObserver)
    {
    CWunderlandInstaller* self = new (ELeave) CWunderlandInstaller(aObserver);
    CleanupStack::PushL(self);
    self->ConstructL();
    CleanupStack::Pop(self);
    return self;
    }

CWunderlandInstaller::CWunderlandInstaller(MWunderlandInstallerObserver& aObserver)
    : CActive(EPriorityStandard), iObserver(aObserver), iState(EIdle)
    {
    }

void CWunderlandInstaller::ConstructL()
    {
    User::LeaveIfError(iFs.Connect());
    // Handles to our private files can only go to the installer's process
    // from a protected file server session.
    User::LeaveIfError(iFs.ShareProtected());

    // The folder for downloads, on the drive the app is installed on (C:
    // when that's a ROM drive, as on the emulator)
    TFileName exe(RProcess().FileName());
    TChar drive = exe.Length() > 0 ? TChar(exe[0]) : TChar('C');
    drive.UpperCase();
    if (drive == 'Z')
        {
        drive = 'C';
        }
    TFileName privatePath;
    User::LeaveIfError(iFs.PrivatePath(privatePath));   // the private folder, from the root
    iDrive = drive;
    iFolder.Append(drive);
    iFolder.Append(':');
    iFolder.Append(privatePath);
    iFolder.Append(KDownloadFolder);

    // Leftovers from a run that ended mid-install
    CFileMan* fileMan = CFileMan::NewL(iFs);
    TFileName all(iFolder);
    all.Append(KAllFiles);
    fileMan->Delete(all);   // nothing there is fine
    delete fileMan;

    iDownloader = CWunderlandDownloader::NewL(*this);
    iDocHandler = CDocumentHandler::NewL();
    iDocHandler->SetExitObserver(this);

    // The silent install's answers: everything allowed, no online
    // certificate check (the store's packages are unsigned)
    SwiUI::TInstallOptions& options = iOptions();
    options.iUpgrade = SwiUI::EPolicyAllowed;
    options.iOptionalItems = SwiUI::EPolicyAllowed;
    options.iOCSP = SwiUI::EPolicyNotAllowed;
    options.iIgnoreOCSPWarnings = SwiUI::EPolicyAllowed;
    options.iUntrusted = SwiUI::EPolicyAllowed;
    options.iPackageInfo = SwiUI::EPolicyAllowed;
    options.iCapabilities = SwiUI::EPolicyAllowed;
    options.iKillApp = SwiUI::EPolicyAllowed;
    options.iOverwrite = SwiUI::EPolicyAllowed;
    options.iDownload = SwiUI::EPolicyAllowed;
    options.iDrive = iDrive;
    options.iLang = ELangNone;
    options.iUsePhoneLang = ETrue;
    // Without iUpgradeData (see WunderlandSwInst.h): a server that knows it
    // keeps its default, one that doesn't isn't sent too much
    iOptionsSent.Set(iOptions.Ptr(), _FOFF(SwiUI::TInstallOptions, iUpgradeData));

    CActiveScheduler::Add(this);
    }

CWunderlandInstaller::~CWunderlandInstaller()
    {
    Cancel();                // a silent install: cancelled, then the launcher closed
    CloseLauncher();
    delete iDownloader;      // cancels a download and deletes its partial file
    delete iDocHandler;      // closes an open installer
    DeleteFile();
    iFs.Close();
    }

TBool CWunderlandInstaller::IsBusy() const
    {
    return iState != EIdle;
    }

TBool CWunderlandInstaller::StartL(const TDesC& aUrl, const TDesC& aFileName, TBool aExternal)
    {
    if (IsBusy())
        {
        User::Leave(KErrInUse);
        }
    if (aExternal)
        {
        CAknQueryDialog* query = CAknQueryDialog::NewL();
        if (!query->ExecuteLD(R_WUNDERLAND_CONFIRM_QUERY, KExternalQuery))
            {
            return EFalse;
            }
        }

    TFileName path(iFolder);
    if (aFileName.Length() == 0 || path.Length() + aFileName.Length() > path.MaxLength())
        {
        User::Leave(KErrArgument);
        }
    path.Append(aFileName);

    iDownloader->StartL(aUrl, path);
    iPath.Copy(path);
    iState = EDownloading;
    return ETrue;
    }

void CWunderlandInstaller::CancelDownload()
    {
    if (iState == EDownloading)
        {
        iDownloader->CancelDownload();
        Finish(KErrCancel);
        }
    }

// ---------------------------------------------------------------------------
// Download
// ---------------------------------------------------------------------------

void CWunderlandInstaller::HandleDownloadProgress(TInt aReceived, TInt aTotal)
    {
    if (iState == EDownloading)
        {
        iObserver.HandleInstallProgress(aReceived, aTotal);
        }
    }

// From the downloader's RunL, not the HTTP callback: the installer can open here.
void CWunderlandInstaller::HandleDownloadFinishedL(TInt aError)
    {
    if (iState != EDownloading)
        {
        return;
        }
    if (aError != KErrNone)
        {
        Finish(aError);
        return;
        }
    iObserver.HandleInstallDownloaded();
    TRAPD(err, InstallL());
    if (err != KErrNone)
        {
        Finish(err);
        }
    }

// ---------------------------------------------------------------------------
// Install
// ---------------------------------------------------------------------------

void CWunderlandInstaller::InstallL()
    {
    User::LeaveIfError(iFile.Open(iFs, iPath, EFileRead | EFileShareReadersOnly));
    iFileOpen = ETrue;
    if (!StartSilent())
        {
        OpenInstallerL();
        }
    }

TBool CWunderlandInstaller::StartSilent()
    {
    if (!EndsWith(iPath, KSisExtension) && !EndsWith(iPath, KSisxExtension))
        {
        return EFalse;
        }
    const TInt err = iLauncher.Connect();
    if (err != KErrNone)
        {
        TBuf<KMaxSilentFailed> text;
        text.Format(KSilentFailed, err);
        CAknInformationNote* note = new CAknInformationNote(EFalse);
        if (note)
            {
            TRAP_IGNORE(note->ExecuteLD(text));
            }
        return EFalse;
        }
    iLauncherOpen = ETrue;
    iLauncher.SilentInstall(iStatus, iFile, iOptionsSent);
    SetActive();
    iState = ESilent;
    return ETrue;
    }

void CWunderlandInstaller::RunL()
    {
    CloseLauncher();
    const TInt result = iStatus.Int();
    if (result == KErrNone)
        {
        Finish(KErrNone);
        return;
        }
    // The installer with its questions says what's wrong, or installs it
    // after all (a package the silent install refuses)
    TBuf<KMaxSilentFailed> text;
    text.Format(KSilentFailed, result);
    CAknInformationNote* note = new (ELeave) CAknInformationNote(ETrue);
    note->ExecuteLD(text);
    OpenInstallerL();
    }

void CWunderlandInstaller::DoCancel()
    {
    iLauncher.CancelAsyncRequest(SwiUI::ERequestSilentInstallHandle);
    }

TInt CWunderlandInstaller::RunError(TInt aError)
    {
    Finish(aError);
    return KErrNone;
    }

void CWunderlandInstaller::CloseLauncher()
    {
    if (iLauncherOpen)
        {
        iLauncher.Close();
        iLauncherOpen = EFalse;
        }
    }

void CWunderlandInstaller::OpenInstallerL()
    {
    TDataType type;   // empty: recognised from the file
    iState = EInstalling;
    const TInt err = iDocHandler->OpenFileEmbeddedL(iFile, type);
    if (err != KErrNone)
        {
        User::Leave(err);   // KUserCancel included: no installer to wait for
        }
    // HandleServerAppExit() once the installer closes
    }

void CWunderlandInstaller::HandleServerAppExit(TInt aReason)
    {
    if (iState == EInstalling)
        {
        Finish(KErrNone);
        }
    // Avkon's default: closes this app too if the user chose Exit there
    MAknServerAppExitObserver::HandleServerAppExit(aReason);
    }

// ---------------------------------------------------------------------------
// The end
// ---------------------------------------------------------------------------

void CWunderlandInstaller::Finish(TInt aError)
    {
    iState = EIdle;
    DeleteFile();
    TRAP_IGNORE(ShowErrorL(aError));
    TRAP_IGNORE(iObserver.HandleInstallDoneL());
    }

void CWunderlandInstaller::DeleteFile()
    {
    if (iFileOpen)
        {
        iFile.Close();
        iFileOpen = EFalse;
        }
    if (iPath.Length() > 0)
        {
        iFs.Delete(iPath);   // gone already is fine
        iPath.Zero();
        }
    }

void CWunderlandInstaller::ShowErrorL(TInt aError)
    {
    switch (aError)
        {
        case KErrNone:
        case KErrCancel:
        case KUserCancel:
            return;
        case KErrDiskFull:
        case KErrNoMemory:
            CEikonEnv::Static()->HandleError(aError);   // the system's own text
            return;
        default:
            break;
        }
    const TDesC* text = &KDownloadFailed();
    if (aError == KErrNotFound)
        {
        text = &KDownloadNotFound();
        }
    else if (aError == KMimeNotSupported)
        {
        text = &KCantOpen();
        }
    CAknErrorNote* note = new (ELeave) CAknErrorNote(ETrue);
    note->ExecuteLD(*text);
    }
