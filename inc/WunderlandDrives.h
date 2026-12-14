// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDDRIVES_H__
#define __WUNDERLANDDRIVES_H__

#include <e32base.h>
#include <f32file.h>

const TInt KWunderlandMaxDriveName = 32;   // "Memory card (F:)"

// The drives downloads and installs can go to. S60 3rd Edition (9.1) has no
// DriveInfo API: drives are told apart by RFs::Drive()'s attributes.
namespace WunderlandDrives
    {
    enum TKind
        {
        EPhone,   // C:
        EMass,    // internal, not removable, not C: (mass memory)
        ECard     // removable (memory card)
        };

    struct TDrive
        {
        TChar iLetter;   // upper case
        TKind iKind;
        TInt64 iFree;    // bytes
        };

    // Writable drives with media present, in letter order. Leaves out ROM,
    // RAM disks, remote, substituted, write-protected and locked drives,
    // and any whose volume can't be read.
    void ListL(RFs& aFs, RArray<TDrive>& aDrives);
    // EFalse: that drive isn't available now (e.g. the card is out)
    TBool Find(RFs& aFs, TChar aLetter, TDrive& aDrive);
    // "Phone memory (C:)", "Mass memory (E:)", "Memory card (F:)"
    void Name(const TDrive& aDrive, TDes& aName);
    // For a drive that isn't there now: "F: (not available)"; C: by its name
    void NameFromLetter(TChar aLetter, TDes& aName);
    // "1.2 GB free", "350 MB free", "800 kB free"
    void FormatFree(TInt64 aFree, TDes& aText);
    // The drive the app runs from; C: when that's ROM (Z:)
    TChar AppDrive();
    // A native list query "Install to" of the available drives with their
    // free space, for a download. aLetter is preselected and gets the
    // choice. EFalse on Cancel (or no drive).
    TBool ChooseL(RFs& aFs, TUint& aLetter);
    }

#endif // __WUNDERLANDDRIVES_H__
