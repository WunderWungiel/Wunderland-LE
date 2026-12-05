#include <aknnotewrappers.h>
#include <aknquerydialog.h>
#include <apmstd.h>
#include <avkon.hrh>
#include <documenthandler.h>
#include <eikenv.h>
#include "WunderlandDrives.h"
#include "WunderlandInstaller.h"
#include "WunderlandSettings.h"
#include "WunderlandLE_0xE4F76EAD.rsg"

namespace
    {
    _LIT(KDownloadFolder, "downloads\\");
    _LIT(KAllFiles, "*");
    _LIT(KExternalQuery, "This file is on another site and may fail to download. Download anyway?");
    _LIT(KDownloadFailed, "Download failed");
    _LIT(KDownloadNotFound, "The file isn't on the server");
    _LIT(KCantOpen, "The phone can't open this file");
    _LIT(KNoSpaceQuery, "Not enough space on %S. Choose another memory?");
    _LIT(KSisExtension, ".sis");
    _LIT(KSisxExtension, ".sisx");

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

    TRAP_IGNORE(DeleteLeftoversL());   // a drive that can't be read keeps its files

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
    options.iDrive = WunderlandDrives::AppDrive();   // StartL() sets the chosen one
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

// Leftovers from a run that ended mid-install, on every drive a download
// may have gone to
void CWunderlandInstaller::DeleteLeftoversL()
    {
    TFileName privatePath;
    User::LeaveIfError(iFs.PrivatePath(privatePath));   // the private folder, from the root
    RArray<WunderlandDrives::TDrive> drives;
    CleanupClosePushL(drives);
    WunderlandDrives::ListL(iFs, drives);
    CFileMan* fileMan = CFileMan::NewL(iFs);
    CleanupStack::PushL(fileMan);
    for (TInt i = 0; i < drives.Count(); i++)
        {
        TFileName all;
        all.Append(drives[i].iLetter);
        all.Append(':');
        all.Append(privatePath);
        all.Append(KDownloadFolder);
        all.Append(KAllFiles);
        fileMan->Delete(all);   // nothing there is fine
        }
    CleanupStack::PopAndDestroy(fileMan);
    CleanupStack::PopAndDestroy(&drives);
    }

// The setting's drive if it's in the phone now; otherwise ("Ask every
// time", or the card is out) the user chooses. Then, for a known size, a
// drive with less than twice that free (the file, then the installed
// files) offers another choice; that one isn't checked again.
TBool CWunderlandInstaller::ChooseDriveL(TInt aSize, TChar& aDrive)
    {
    TUint letter = WunderlandSettings::InstallDrive(iFs);
    WunderlandDrives::TDrive drive;
    if (letter == WunderlandSettings::KAskDrive || !WunderlandDrives::Find(iFs, TChar(letter), drive))
        {
        if (letter != WunderlandSettings::KAskDrive)
            {
            letter = WunderlandDrives::AppDrive();   // preselected instead of the missing one
            }
        if (!WunderlandDrives::ChooseL(iFs, letter))
            {
            return EFalse;
            }
        if (!WunderlandDrives::Find(iFs, TChar(letter), drive))
            {
            User::Leave(KErrNotReady);   // gone while the list was open
            }
        }
    if (aSize > 0 && drive.iFree < TInt64(aSize) * 2)
        {
        TBuf<KWunderlandMaxDriveName> name;
        WunderlandDrives::Name(drive, name);
        TBuf<KWunderlandMaxDriveName + 64> prompt;
        prompt.Format(KNoSpaceQuery, &name);
        CAknQueryDialog* query = CAknQueryDialog::NewL();
        if (!query->ExecuteLD(R_WUNDERLAND_CONFIRM_QUERY, prompt))
            {
            return EFalse;
            }
        letter = drive.iLetter;
        if (!WunderlandDrives::ChooseL(iFs, letter))
            {
            return EFalse;
            }
        if (!WunderlandDrives::Find(iFs, TChar(letter), drive))
            {
            User::Leave(KErrNotReady);
            }
        }
    aDrive = drive.iLetter;
    return ETrue;
    }

TBool CWunderlandInstaller::StartL(const TDesC& aUrl, const TDesC& aFileName, TBool aExternal,
                                   TInt aSize)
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
    // An external file's size isn't known (the store doesn't host it)
    TChar drive;
    if (!ChooseDriveL(aExternal ? KErrNotFound : aSize, drive))
        {
        return EFalse;
        }

    TFileName privatePath;
    User::LeaveIfError(iFs.PrivatePath(privatePath));   // the private folder, from the root
    iFolder.Zero();
    iFolder.Append(drive);
    iFolder.Append(':');
    iFolder.Append(privatePath);
    iFolder.Append(KDownloadFolder);
    iOptions().iDrive = drive;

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
    if (iLauncher.Connect() != KErrNone)
        {
        return EFalse;   // e.g. no TrustedUI: the installer with questions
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
