#include <f32file.h>
#include <s32file.h>
#include "WunderlandAccountStore.h"

namespace
    {
    _LIT(KFileName, "account.dat");
    const TInt32 KFileVersion = 1;

    // The private folder is only protected while its drive is in the phone:
    // on a memory card taken to a PC anyone can read it. The token is a
    // password for 90 days, so it always lives on C:, wherever the app is
    // installed.
    void FilePathL(RFs& aFs, TDes& aPath, TChar aDrive = 'C')
        {
        TFileName privatePath;
        User::LeaveIfError(aFs.PrivatePath(privatePath));   // from the root
        aPath.Zero();
        aPath.Append(aDrive);
        aPath.Append(':');
        aPath.Append(privatePath);
        aPath.Append(KFileName);
        }

    // Earlier versions kept the file on the drive the app is installed on.
    // Deleted unread (the user signs in again), so no copy stays on a card.
    void ForgetOldFile(RFs& aFs)
        {
        TFileName exe(RProcess().FileName());
        TChar drive = exe.Length() > 0 ? TChar(exe[0]) : TChar('C');
        drive.UpperCase();
        if (drive == 'C' || drive == 'Z')
            {
            return;
            }
        TFileName path;
        TRAPD(err, FilePathL(aFs, path, drive));
        if (err == KErrNone)
            {
            aFs.Delete(path);   // nothing there is fine
            }
        }

    void WriteL(RFs& aFs, const TDesC& aPath, const TDesC& aToken, const TDesC& aUsername)
        {
        RFileWriteStream stream;
        User::LeaveIfError(stream.Replace(aFs, aPath, EFileWrite));
        CleanupClosePushL(stream);
        stream.WriteInt32L(KFileVersion);
        stream << aToken;
        stream << aUsername;
        stream.CommitL();
        CleanupStack::PopAndDestroy(&stream);
        }

    void LoadL(RFs& aFs, TDes& aToken, TDes& aUsername)
        {
        TFileName path;
        FilePathL(aFs, path);
        RFileReadStream stream;
        User::LeaveIfError(stream.Open(aFs, path, EFileRead | EFileShareReadersOnly));
        CleanupClosePushL(stream);
        if (stream.ReadInt32L() != KFileVersion)
            {
            User::Leave(KErrCorrupt);
            }
        // Leaves with KErrOverflow if longer than the descriptor
        stream >> aToken;
        stream >> aUsername;
        CleanupStack::PopAndDestroy(&stream);
        }
    }

TInt WunderlandAccountStore::Load(RFs& aFs, TDes& aToken, TDes& aUsername)
    {
    ForgetOldFile(aFs);
    TRAPD(err, LoadL(aFs, aToken, aUsername));
    if (err == KErrPathNotFound)
        {
        err = KErrNotFound;
        }
    else if (err == KErrEof || err == KErrOverflow)
        {
        err = KErrCorrupt;
        }
    if (err == KErrNone && aToken.Length() == 0)
        {
        err = KErrCorrupt;
        }
    if (err != KErrNone)
        {
        aToken.Zero();
        aUsername.Zero();
        }
    return err;
    }

// Written to a temporary file first, so a failure never leaves half a file.
void WunderlandAccountStore::SaveL(RFs& aFs, const TDesC& aToken, const TDesC& aUsername)
    {
    _LIT(KTempSuffix, ".tmp");
    TFileName path;
    FilePathL(aFs, path);
    TFileName temp(path);
    temp.Append(KTempSuffix);
    TInt err = aFs.MkDirAll(temp);
    if (err != KErrNone && err != KErrAlreadyExists)
        {
        User::Leave(err);
        }
    TRAP(err, WriteL(aFs, temp, aToken, aUsername));
    if (err == KErrNone)
        {
        err = aFs.Replace(temp, path);
        }
    if (err != KErrNone)
        {
        aFs.Delete(temp);
        User::Leave(err);
        }
    }

void WunderlandAccountStore::Forget(RFs& aFs)
    {
    TFileName path;
    TRAPD(err, FilePathL(aFs, path));
    if (err == KErrNone)
        {
        aFs.Delete(path);
        }
    }
