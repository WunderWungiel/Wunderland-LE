// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDLINK_H__
#define __WUNDERLANDLINK_H__

#include <e32std.h>

// wunderland:// links, passed on by the scheme handler plug-in
// (WunderlandSchemeHandler.h). Any web page or app can send one, so they are
// parsed strictly.
namespace WunderlandLink
    {
    // The item a link opens: "wunderland://item/<id>" or
    // "wunderland:item/<id>", the scheme and "item" in any case, one trailing
    // "/" allowed, the id decimal, 1 to KMaxTInt. 0 for anything else.
    TInt ItemId(const TDesC8& aLink);
    }

#endif // __WUNDERLANDLINK_H__
