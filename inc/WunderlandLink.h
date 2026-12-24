// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDLINK_H__
#define __WUNDERLANDLINK_H__

#include <e32std.h>

const TInt KMaxLinkTypeId = 32;

// A wunderland:// link, passed on by the scheme handler plug-in
// (WunderlandSchemeHandler.h). Any web page or app can send one, so it's
// parsed strictly. The paths are the web store's own:
//   wunderland://item/<id>                         an item
//   wunderland://content/<type>                    all entries of a content type
//   wunderland://content/<type>?category_id=<id>   one category's entries
//   wunderland://content/<type>/browse             the type's categories
// "wunderland:" works like "wunderland://", letters may be in any case and
// one trailing "/" is allowed. An id is decimal, 1 to KMaxTInt; a type is 1
// to KMaxLinkTypeId ASCII letters, digits, "-" and "_". Other parameters
// (the web store's sort, page) are ignored.
class TWunderlandLink
    {
public:
    enum TKind
        {
        ENone,      // not a link to a page
        EItem,      // iId
        EContent,   // iType; iId is a category, 0: the whole type
        EBrowse     // iType
        };

    TWunderlandLink();
    TWunderlandLink(const TDesC8& aLink);
private:
    void ParseContent(const TDesC8& aPath);   // after "content/"
public:
    TKind iKind;
    TInt iId;
    TBuf<KMaxLinkTypeId> iType;   // "apps"
    };

#endif // __WUNDERLANDLINK_H__
