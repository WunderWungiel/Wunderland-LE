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
    : iObserver(aObserver), iState(EIdle)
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
    }

CWunderlandInstaller::~CWunderlandInstaller()
    {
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
