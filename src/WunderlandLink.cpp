// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include "WunderlandLink.h"

namespace
    {
    _LIT8(KScheme, "wunderland:");
    _LIT8(KSlashes, "//");
    _LIT8(KItem, "item/");

    // Drops aPrefix (in any case) from the start of aText, if it's there.
    TBool Skip(TPtrC8& aText, const TDesC8& aPrefix)
        {
        const TInt length = aPrefix.Length();
        if (aText.Length() < length || aText.Left(length).CompareF(aPrefix) != 0)
            {
            return EFalse;
            }
        aText.Set(aText.Mid(length));
        return ETrue;
        }
    }

TInt WunderlandLink::ItemId(const TDesC8& aLink)
    {
    TPtrC8 rest(aLink);
    if (!Skip(rest, KScheme))
        {
        return 0;
        }
    Skip(rest, KSlashes);   // optional
    if (!Skip(rest, KItem))
        {
        return 0;
        }
    TInt length = rest.Length();
    if (length > 0 && rest[length - 1] == '/')
        {
        --length;
        }
    // Not TLex8::Val(): it takes a sign
    TInt id = 0;
    for (TInt i = 0; i < length; ++i)
        {
        const TInt digit = rest[i] - '0';
        if (digit < 0 || digit > 9 || id > (KMaxTInt - digit) / 10)
            {
            return 0;   // not a digit, or too large
            }
        id = id * 10 + digit;
        }
    return id;   // 0 also when there were no digits
    }
