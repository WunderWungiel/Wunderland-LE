// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <f32file.h>
#include <s32file.h>
#include "WunderlandDrives.h"
#include "WunderlandPlatform.h"
#include "WunderlandPrivateFile.h"
#include "WunderlandSettings.h"

namespace
    {
    _LIT(KFileName, "settings.dat");
    // 1: the install drive. 2: then the platform (an int8). 3: then the
    // list sort (an int8).
    const TUint8 KFileVersion1 = 1;
    const TUint8 KFileVersion2 = 2;
    const TUint8 KFileVersion = 3;

    struct TValues
        {
        TUint iDrive;
        TInt iPlatform;
        TInt iListSort;
        };

    TBool ValidDrive(TUint aDrive)
        {
        return aDrive == WunderlandSettings::KAskDrive || (aDrive >= 'A' && aDrive <= 'Z');
        }

    TBool ValidPlatform(TInt aPlatform)
        {
        return aPlatform == WunderlandSettings::KPlatformAuto || WunderlandPlatform::IsValid(aPlatform);
        }

    TBool ValidListSort(TInt aSort)
        {
        return aSort >= 0 && aSort < WunderlandSettings::KListSortCount;
        }

    void ReadL(RFs& aFs, TValues& aValues)
        {
        TFileName path;
        WunderlandPrivateFile::PathL(aFs, KFileName, path);
        RFileReadStream stream;
        User::LeaveIfError(stream.Open(aFs, path, EFileRead | EFileShareReadersOnly));
        CleanupClosePushL(stream);
        const TUint8 version = stream.ReadUint8L();
        if (version != KFileVersion1 && version != KFileVersion2 && version != KFileVersion)
            {
            User::Leave(KErrCorrupt);
            }
        aValues.iDrive = stream.ReadUint32L();
        if (version >= KFileVersion2)
            {
            aValues.iPlatform = stream.ReadInt8L();
            }
        if (version >= KFileVersion)
            {
            aValues.iListSort = stream.ReadInt8L();
            }
        CleanupStack::PopAndDestroy(&stream);
        }

    // What is saved, each value checked on its own: a damaged one gets its
    // default and the others are kept. Values an older file doesn't have
    // keep their defaults.
    TValues Read(RFs& aFs)
        {
        TValues values;
        values.iDrive = WunderlandDrives::AppDrive();
        values.iPlatform = WunderlandSettings::KPlatformAuto;
        values.iListSort = WunderlandSettings::ESortRecentlyUpdated;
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
            if (ValidListSort(saved.iListSort))
                {
                values.iListSort = saved.iListSort;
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
        stream.WriteInt8L(aValues.iListSort);
        stream.CommitL();
        CleanupStack::PopAndDestroy(&stream);
        }

    // Written to a temporary file first, so a failure never leaves half a file.
    void WriteL(RFs& aFs, const TValues& aValues)
        {
        TFileName path;
        TFileName temp;
        WunderlandPrivateFile::PrepareSaveL(aFs, KFileName, path, temp);
        TRAPD(err, WriteStreamL(aFs, temp, aValues));
        WunderlandPrivateFile::CommitSaveL(aFs, path, temp, err);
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

TInt WunderlandSettings::ListSort(RFs& aFs)
    {
    return Read(aFs).iListSort;
    }

void WunderlandSettings::SetListSortL(RFs& aFs, TInt aSort)
    {
    if (!ValidListSort(aSort))
        {
        User::Leave(KErrArgument);
        }
    TValues values = Read(aFs);
    values.iListSort = aSort;
    WriteL(aFs, values);
    }
