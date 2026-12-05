#include <f32file.h>
#include <s32file.h>
#include "WunderlandDrives.h"
#include "WunderlandPlatform.h"
#include "WunderlandSettings.h"

namespace
    {
    _LIT(KFileName, "settings.dat");
    _LIT(KTempSuffix, ".tmp");
    // 1: the install drive. 2: then the platform (an int8).
    const TUint8 KFileVersion1 = 1;
    const TUint8 KFileVersion = 2;

    struct TValues
        {
        TUint iDrive;
        TInt iPlatform;
        };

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

    TBool ValidDrive(TUint aDrive)
        {
        return aDrive == WunderlandSettings::KAskDrive || (aDrive >= 'A' && aDrive <= 'Z');
        }

    TBool ValidPlatform(TInt aPlatform)
        {
        return aPlatform == WunderlandSettings::KPlatformAuto || WunderlandPlatform::IsValid(aPlatform);
        }

    void ReadL(RFs& aFs, TValues& aValues)
        {
        TFileName path;
        FilePathL(aFs, path);
        RFileReadStream stream;
        User::LeaveIfError(stream.Open(aFs, path, EFileRead | EFileShareReadersOnly));
        CleanupClosePushL(stream);
        const TUint8 version = stream.ReadUint8L();
        if (version != KFileVersion1 && version != KFileVersion)
            {
            User::Leave(KErrCorrupt);
            }
        aValues.iDrive = stream.ReadUint32L();
        aValues.iPlatform = (version == KFileVersion1)
            ? WunderlandSettings::KPlatformAuto : stream.ReadInt8L();
        CleanupStack::PopAndDestroy(&stream);
        }

    // What is saved, each value checked on its own: a damaged one gets its
    // default and the other is kept.
    TValues Read(RFs& aFs)
        {
        TValues values;
        values.iDrive = WunderlandDrives::AppDrive();
        values.iPlatform = WunderlandSettings::KPlatformAuto;
        TValues saved = values;
        TRAPD(err, ReadL(aFs, saved));
        if (err == KErrNone)
            {
            if (ValidDrive(saved.iDrive))
                {
                values.iDrive = saved.iDrive;
                }
            if (ValidPlatform(saved.iPlatform))
                {
                values.iPlatform = saved.iPlatform;
                }
            }
        return values;
        }

    void WriteStreamL(RFs& aFs, const TDesC& aPath, const TValues& aValues)
        {
        RFileWriteStream stream;
        User::LeaveIfError(stream.Replace(aFs, aPath, EFileWrite));
        CleanupClosePushL(stream);
        stream.WriteUint8L(KFileVersion);
        stream.WriteUint32L(aValues.iDrive);
        stream.WriteInt8L(aValues.iPlatform);
        stream.CommitL();
        CleanupStack::PopAndDestroy(&stream);
        }

    // Written to a temporary file first, so a failure never leaves half a file.
    void WriteL(RFs& aFs, const TValues& aValues)
        {
        TInt err = aFs.CreatePrivatePath(EDriveC);
        if (err != KErrNone && err != KErrAlreadyExists)
            {
            User::Leave(err);
            }
        TFileName path;
        FilePathL(aFs, path);
        TFileName temp(path);
        temp.Append(KTempSuffix);
        TRAP(err, WriteStreamL(aFs, temp, aValues));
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
    }

TUint WunderlandSettings::InstallDrive(RFs& aFs)
    {
    return Read(aFs).iDrive;
    }

void WunderlandSettings::SetInstallDriveL(RFs& aFs, TUint aDrive)
    {
    TChar letter(aDrive);
    letter.UpperCase();
    aDrive = letter;
    if (!ValidDrive(aDrive))
        {
        User::Leave(KErrArgument);
        }
    TValues values = Read(aFs);
    values.iDrive = aDrive;
    WriteL(aFs, values);
    }

TInt WunderlandSettings::Platform(RFs& aFs)
    {
    return Read(aFs).iPlatform;
    }

void WunderlandSettings::SetPlatformL(RFs& aFs, TInt aPlatform)
    {
    if (!ValidPlatform(aPlatform))
        {
        User::Leave(KErrArgument);
        }
    TValues values = Read(aFs);
    values.iPlatform = aPlatform;
    WriteL(aFs, values);
    }
