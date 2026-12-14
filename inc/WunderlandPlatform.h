// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDPLATFORM_H__
#define __WUNDERLANDPLATFORM_H__

#include <e32base.h>

class RFs;

// The store's platforms this app can filter by (its platform ids). The store
// tags an item with every platform it runs on (none: all platforms), and
// matches exactly, so a phone sends only its own platform.
namespace WunderlandPlatform
    {
    enum TPlatform
        {
        EAll = 0,       // no filter: every item
        ES60v3 = 1,     // S60 3rd Edition (Symbian 9.1-9.3)
        ES60v5 = 2,     // S60 5th Edition (9.4; also Symbian^2)
        ESymbian3 = 3   // Symbian^3, Anna, Belle
        };
    const TInt KCount = 4;

    // The phone's platform from the highest Z:\system\install\Series60vX.Y.sis
    // stub: 3.x S60v3, 5.0-5.1 S60v5, 5.2 and later Symbian^3. EAll if
    // there's none (or the directory can't be read).
    TPlatform Detect(RFs& aFs);

    // The id for ?platform= ("s60v3"); KNullDesC for EAll.
    const TDesC& Id(TPlatform aPlatform);
    // "S60 3rd Edition", ..., "All platforms"
    const TDesC& Name(TPlatform aPlatform);

    // EFalse for a value that isn't a TPlatform (a damaged settings file)
    TBool IsValid(TInt aValue);
    }

#endif // __WUNDERLANDPLATFORM_H__
