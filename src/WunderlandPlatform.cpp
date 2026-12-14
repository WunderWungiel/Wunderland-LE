// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include <f32file.h>
#include "WunderlandPlatform.h"

namespace
    {
    // Every S60 phone has a stub per platform version it supports in ROM
    // (Series60v3.0.sis, ..., Series60v5.5.sis on Belle FP2); the wildcard
    // match is case-insensitive.
    _LIT(KStubPattern, "Z:\\system\\install\\Series60v*.sis");
    const TInt KStubPrefixLength = 9;   // "Series60v"

    _LIT(KIdS60v3, "s60v3");
    _LIT(KIdS60v5, "s60v5");
    _LIT(KIdSymbian3, "symbian3");
    _LIT(KNameAll, "All platforms");
    _LIT(KNameS60v3, "S60 3rd Edition");
    _LIT(KNameS60v5, "S60 5th Edition");
    _LIT(KNameSymbian3, "Symbian^3");

    // "Series60v5.2.sis" -> 5, 2. EFalse if the name isn't in that form.
    TBool ParseStub(const TDesC& aName, TInt& aMajor, TInt& aMinor)
        {
        if (aName.Length() <= KStubPrefixLength)
            {
            return EFalse;
            }
        TLex lex(aName.Mid(KStubPrefixLength));
        if (lex.Val(aMajor) != KErrNone || lex.Get() != '.' || lex.Val(aMinor) != KErrNone)
            {
            return EFalse;
            }
        return lex.Get() == '.';   // then "sis"
        }

    WunderlandPlatform::TPlatform DetectL(RFs& aFs)
        {
        CDir* dir = NULL;
        User::LeaveIfError(aFs.GetDir(KStubPattern, KEntryAttNormal, ESortNone, dir));
        CleanupStack::PushL(dir);
        TInt major = -1;
        TInt minor = -1;
        for (TInt i = 0; i < dir->Count(); i++)
            {
            TInt stubMajor;
            TInt stubMinor;
            // Compared as numbers: 5.10 would be above 5.2
            if (ParseStub((*dir)[i].iName, stubMajor, stubMinor)
                && (stubMajor > major || (stubMajor == major && stubMinor > minor)))
                {
                major = stubMajor;
                minor = stubMinor;
                }
            }
        CleanupStack::PopAndDestroy(dir);

        if (major == 3)
            {
            return WunderlandPlatform::ES60v3;
            }
        if (major == 5 && minor <= 1)
            {
            return WunderlandPlatform::ES60v5;
            }
        if (major >= 5)
            {
            return WunderlandPlatform::ESymbian3;
            }
        return WunderlandPlatform::EAll;   // no stub, or one we don't know
        }
    }

WunderlandPlatform::TPlatform WunderlandPlatform::Detect(RFs& aFs)
    {
    TPlatform platform = EAll;
    TRAPD(err, platform = DetectL(aFs));
    return (err == KErrNone) ? platform : EAll;
    }

const TDesC& WunderlandPlatform::Id(TPlatform aPlatform)
    {
    switch (aPlatform)
        {
        case ES60v3:    return KIdS60v3;
        case ES60v5:    return KIdS60v5;
        case ESymbian3: return KIdSymbian3;
        default:        return KNullDesC;
        }
    }

const TDesC& WunderlandPlatform::Name(TPlatform aPlatform)
    {
    switch (aPlatform)
        {
        case ES60v3:    return KNameS60v3;
        case ES60v5:    return KNameS60v5;
        case ESymbian3: return KNameSymbian3;
        default:        return KNameAll;
        }
    }

TBool WunderlandPlatform::IsValid(TInt aValue)
    {
    return aValue >= 0 && aValue < KCount;
    }
