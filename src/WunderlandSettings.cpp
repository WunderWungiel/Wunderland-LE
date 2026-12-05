#include <f32file.h>
#include <s32file.h>
#include "WunderlandDrives.h"
#include "WunderlandSettings.h"

namespace
    {
    _LIT(KFileName, "settings.dat");
    _LIT(KTempSuffix, ".tmp");
    const TUint8 KFileVersion = 1;

    void FilePathL(RFs& aFs, TDes& aPath)
        {
        TFileName privatePath;
        User::LeaveIfError(aFs.PrivatePath(privatePath));   // from the root
        aPath.Zero();
        aPath.Append('C');
        aPath.Append(':');
        aPath.Append(privatePath);
        aPath.Append(KFileName);
        }

    TBool Valid(TUint aDrive)
        {
        return aDrive == WunderlandSettings::KAskDrive || (aDrive >= 'A' && aDrive <= 'Z');
        }

    TUint ReadL(RFs& aFs)
        {
        TFileName path;
        FilePathL(aFs, path);
        RFileReadStream stream;
        User::LeaveIfError(stream.Open(aFs, path, EFileRead | EFileShareReadersOnly));
        CleanupClosePushL(stream);
        if (stream.ReadUint8L() != KFileVersion)
            {
            User::Leave(KErrCorrupt);
            }
        const TUint drive = stream.ReadUint32L();
        CleanupStack::PopAndDestroy(&stream);
        return drive;
        }

    void WriteL(RFs& aFs, const TDesC& aPath, TUint aDrive)
        {
        RFileWriteStream stream;
        User::LeaveIfError(stream.Replace(aFs, aPath, EFileWrite));
        CleanupClosePushL(stream);
        stream.WriteUint8L(KFileVersion);
        stream.WriteUint32L(aDrive);
        stream.CommitL();
        CleanupStack::PopAndDestroy(&stream);
        }
    }

TUint WunderlandSettings::InstallDrive(RFs& aFs)
    {
    TUint drive = 0;
    TRAPD(err, drive = ReadL(aFs));
    if (err != KErrNone || !Valid(drive))
        {
        return WunderlandDrives::AppDrive();
        }
    return drive;
    }

// Written to a temporary file first, so a failure never leaves half a file.
void WunderlandSettings::SetInstallDriveL(RFs& aFs, TUint aDrive)
    {
    TChar letter(aDrive);
    letter.UpperCase();
    aDrive = letter;
    if (!Valid(aDrive))
        {
        User::Leave(KErrArgument);
        }
    TInt err = aFs.CreatePrivatePath(EDriveC);
    if (err != KErrNone && err != KErrAlreadyExists)
        {
        User::Leave(err);
        }
    TFileName path;
    FilePathL(aFs, path);
    TFileName temp(path);
    temp.Append(KTempSuffix);
    TRAP(err, WriteL(aFs, temp, aDrive));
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
