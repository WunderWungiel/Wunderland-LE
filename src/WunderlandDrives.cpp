// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <aknlistquerydialog.h>
#include <aknnotewrappers.h>
#include <badesca.h>
#include "WunderlandDrives.h"
#include "WunderlandLE_0xE4F76EAD.rsg"

namespace
    {
    _LIT(KPhoneMemory, "Phone memory");
    _LIT(KMassMemory, "Mass memory");
    _LIT(KMemoryCard, "Memory card");
    _LIT(KNameFormat, "%S (%c:)");
    _LIT(KMissingFormat, "%c: (not available)");
    _LIT(KNoDrive, "No memory to save the file to");
    _LIT(KGbFree, "%d.%d GB free");
    _LIT(KMbFree, "%d MB free");
    _LIT(KKbFree, "%d kB free");

    const TInt KMaxItem = 64;
    }

void WunderlandDrives::FormatFree(TInt64 aFree, TDes& aText)
    {
    const TInt64 KKb = 1024;
    const TInt64 KMb = KKb * 1024;
    const TInt64 KGb = KMb * 1024;
    if (aFree >= KGb)
        {
        const TInt tenths = I64INT((aFree * 10) / KGb);
        aText.Format(KGbFree, tenths / 10, tenths % 10);
        }
    else if (aFree >= KMb)
        {
        aText.Format(KMbFree, I64INT(aFree / KMb));
        }
    else
        {
        aText.Format(KKbFree, I64INT(aFree / KKb));
        }
    }

namespace
    {
    // EFalse: not a drive to write downloads to
    TBool Usable(RFs& aFs, TInt aDrive, WunderlandDrives::TDrive& aResult)
        {
        TDriveInfo info;
        if (aFs.Drive(info, aDrive) != KErrNone)
            {
            return EFalse;
            }
        const TBool isC = (aDrive == EDriveC);
        switch (info.iType)
            {
            case EMediaNotPresent:
            case EMediaUnknown:
            case EMediaRom:
            case EMediaRemote:
                return EFalse;
            case EMediaRam:
                if (!isC)   // D:, a RAM disk emptied at every restart
                    {
                    return EFalse;
                    }
                break;
            default:
                break;
            }
        if (info.iDriveAtt & (KDriveAttRom | KDriveAttRemote | KDriveAttSubsted))
            {
            return EFalse;
            }
        if (info.iMediaAtt & (KMediaAttWriteProtected | KMediaAttLocked))
            {
            return EFalse;
            }
        TVolumeInfo volume;
        if (aFs.Volume(volume, aDrive) != KErrNone)
            {
            return EFalse;
            }
        TChar letter;
        if (RFs::DriveToChar(aDrive, letter) != KErrNone)
            {
            return EFalse;
            }
        letter.UpperCase();
        aResult.iLetter = letter;
        aResult.iFree = volume.iFree;
        if (isC)
            {
            aResult.iKind = WunderlandDrives::EPhone;
            }
        else if (info.iDriveAtt & KDriveAttRemovable)
            {
            aResult.iKind = WunderlandDrives::ECard;
            }
        else
            {
            aResult.iKind = WunderlandDrives::EMass;
            }
        return ETrue;
        }
    }

void WunderlandDrives::ListL(RFs& aFs, RArray<TDrive>& aDrives)
    {
    aDrives.Reset();
    TDriveList list;
    User::LeaveIfError(aFs.DriveList(list));
    for (TInt i = 0; i < KMaxDrives; i++)
        {
        TDrive drive;
        if (list[i] && Usable(aFs, i, drive))
            {
            User::LeaveIfError(aDrives.Append(drive));
            }
        }
    }

TBool WunderlandDrives::Find(RFs& aFs, TChar aLetter, TDrive& aDrive)
    {
    TInt number;
    if (RFs::CharToDrive(aLetter, number) != KErrNone)
        {
        return EFalse;
        }
    TDriveList list;
    if (aFs.DriveList(list) != KErrNone || !list[number])
        {
        return EFalse;
        }
    return Usable(aFs, number, aDrive);
    }

void WunderlandDrives::Name(const TDrive& aDrive, TDes& aName)
    {
    const TDesC* kind = &KMassMemory();
    if (aDrive.iKind == EPhone)
        {
        kind = &KPhoneMemory();
        }
    else if (aDrive.iKind == ECard)
        {
        kind = &KMemoryCard();
        }
    aName.Format(KNameFormat, kind, TUint(aDrive.iLetter));
    }

void WunderlandDrives::NameFromLetter(TChar aLetter, TDes& aName)
    {
    aLetter.UpperCase();
    if (aLetter == 'C')
        {
        aName.Format(KNameFormat, &KPhoneMemory(), TUint(aLetter));
        }
    else
        {
        aName.Format(KMissingFormat, TUint(aLetter));
        }
    }

TChar WunderlandDrives::AppDrive()
    {
    TFileName exe(RProcess().FileName());
    TChar drive = exe.Length() > 0 ? TChar(exe[0]) : TChar('C');
    drive.UpperCase();
    if (drive == 'Z')
        {
        drive = 'C';
        }
    return drive;
    }

TBool WunderlandDrives::ChooseL(RFs& aFs, TUint& aLetter)
    {
    RArray<TDrive> drives;
    CleanupClosePushL(drives);
    ListL(aFs, drives);
    if (drives.Count() == 0)
        {
        CleanupStack::PopAndDestroy(&drives);
        CAknErrorNote* note = new (ELeave) CAknErrorNote(ETrue);
        note->ExecuteLD(KNoDrive);
        return EFalse;
        }

    CDesCArrayFlat* items = new (ELeave) CDesCArrayFlat(drives.Count());
    CleanupStack::PushL(items);
    TInt selected = 0;
    TChar wanted(aLetter);
    wanted.UpperCase();
    for (TInt i = 0; i < drives.Count(); i++)
        {
        TBuf<KMaxItem> item;
        Name(drives[i], item);
        item.Append(' ');
        item.Append(TChar(0x2013));   // en dash
        item.Append(' ');
        TBuf<KMaxItem> free;
        FormatFree(drives[i].iFree, free);
        item.Append(free.Left(item.MaxLength() - item.Length()));
        items->AppendL(item);
        if (drives[i].iLetter == wanted)
            {
            selected = i;
            }
        }

    TInt index = 0;
    CAknListQueryDialog* dialog = new (ELeave) CAknListQueryDialog(&index);
    dialog->PrepareLC(R_WUNDERLAND_LIST_QUERY);
    dialog->SetItemTextArray(items);
    dialog->SetOwnershipType(ELbmDoesNotOwnItemArray);
    dialog->ListBox()->SetCurrentItemIndex(selected);
    const TInt chosen = dialog->RunLD();

    TBool result = EFalse;
    if (chosen && index >= 0 && index < drives.Count())
        {
        aLetter = drives[index].iLetter;
        result = ETrue;
        }
    CleanupStack::PopAndDestroy(items);
    CleanupStack::PopAndDestroy(&drives);
    return result;
    }
