// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#include "WunderlandLink.h"

namespace
    {
    _LIT8(KScheme, "wunderland:");
    _LIT8(KSlashes, "//");
    _LIT8(KItem, "item/");
    _LIT8(KContent, "content/");
    _LIT8(KBrowse, "/browse");
    _LIT8(KCategoryParam, "category_id=");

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

    // Drops aSuffix (in any case) from the end of aText, if it's there.
    TBool SkipEnd(TPtrC8& aText, const TDesC8& aSuffix)
        {
        const TInt length = aSuffix.Length();
        if (aText.Length() < length || aText.Right(length).CompareF(aSuffix) != 0)
            {
            return EFalse;
            }
        aText.Set(aText.Left(aText.Length() - length));
        return ETrue;
        }

    void SkipTrailingSlash(TPtrC8& aText)
        {
        const TInt length = aText.Length();
        if (length > 0 && aText[length - 1] == '/')
            {
            aText.Set(aText.Left(length - 1));
            }
        }

    // 0 if aText isn't a decimal number from 1 to KMaxTInt.
    TInt ParseId(const TDesC8& aText)
        {
        // Not TLex8::Val(): it takes a sign
        TInt id = 0;
        for (TInt i = 0; i < aText.Length(); ++i)
            {
            const TInt digit = aText[i] - '0';
            if (digit < 0 || digit > 9 || id > (KMaxTInt - digit) / 10)
                {
                return 0;   // not a digit, or too large
                }
            id = id * 10 + digit;
            }
        return id;   // 0 also when there were no digits
        }

    TBool IsTypeId(const TDesC8& aText)
        {
        if (aText.Length() == 0 || aText.Length() > KMaxLinkTypeId)
            {
            return EFalse;
            }
        for (TInt i = 0; i < aText.Length(); ++i)
            {
            const TInt c = aText[i];
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')
                  || c == '-' || c == '_'))
                {
                return EFalse;
                }
            }
        return ETrue;
        }
    }

TWunderlandLink::TWunderlandLink()
    : iKind(ENone), iId(0)
    {
    }

TWunderlandLink::TWunderlandLink(const TDesC8& aLink)
    : iKind(ENone), iId(0)
    {
    TPtrC8 rest(aLink);
    if (!Skip(rest, KScheme))
        {
        return;
        }
    Skip(rest, KSlashes);   // optional
    if (Skip(rest, KItem))
        {
        SkipTrailingSlash(rest);
        iId = ParseId(rest);
        iKind = (iId > 0) ? EItem : ENone;
        }
    else if (Skip(rest, KContent))
        {
        ParseContent(rest);
        }
    }

void TWunderlandLink::ParseContent(const TDesC8& aPath)
    {
    TPtrC8 path(aPath);
    TPtrC8 query;
    const TInt mark = aPath.Locate('?');
    if (mark >= 0)
        {
        path.Set(aPath.Left(mark));
        query.Set(aPath.Mid(mark + 1));
        }
    SkipTrailingSlash(path);
    const TBool browse = SkipEnd(path, KBrowse);
    if (!IsTypeId(path))
        {
        return;
        }
    TInt category = 0;
    while (!browse && query.Length() > 0)
        {
        TPtrC8 param(query);
        const TInt end = query.Locate('&');
        if (end >= 0)
            {
            param.Set(query.Left(end));
            query.Set(query.Mid(end + 1));
            }
        else
            {
            query.Set(KNullDesC8);
            }
        if (Skip(param, KCategoryParam))
            {
            category = ParseId(param);
            if (category == 0)
                {
                return;   // not a category: no page
                }
            }
        }
    iType.Copy(path);
    iId = category;
    iKind = browse ? EBrowse : EContent;
    }
