// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDSETTINGS_H__
#define __WUNDERLANDSETTINGS_H__

#include <e32base.h>

class RFs;

// The user's settings between runs: C:\private\E4F76EAD\settings.dat
// (always C:, like the account file).
namespace WunderlandSettings
    {
    const TUint KAskDrive = 0;   // "Ask every time"
    const TInt KPlatformAuto = -1;   // "This phone": WunderlandPlatform::Detect

    // Where downloads and installs go: a drive letter (upper case) or
    // KAskDrive. The app's own drive when nothing is saved or the file is
    // damaged. The drive may not be in the phone now.
    TUint InstallDrive(RFs& aFs);
    void SetInstallDriveL(RFs& aFs, TUint aDrive);

    // Whose apps the lists show: KPlatformAuto or a
    // WunderlandPlatform::TPlatform. KPlatformAuto when nothing is saved or
    // the file is damaged.
    TInt Platform(RFs& aFs);
    void SetPlatformL(RFs& aFs, TInt aPlatform);

    // The order of the category lists and search results (not Home), in
    // the "Sort by" menu's order. ESortRecentlyUpdated when nothing is saved
    // or the value is damaged.
    enum TListSort
        {
        ESortRecentlyUpdated = 0,
        ESortNewest,
        ESortNameAz,
        ESortTopRated
        };
    const TInt KListSortCount = ESortTopRated + 1;
    TInt ListSort(RFs& aFs);
    void SetListSortL(RFs& aFs, TInt aSort);
    }

#endif // __WUNDERLANDSETTINGS_H__
