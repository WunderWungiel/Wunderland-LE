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
    }

#endif // __WUNDERLANDSETTINGS_H__
