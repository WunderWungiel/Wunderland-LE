// SPDX-FileCopyrightText: 2026 Wunder Wungiel
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef __WUNDERLANDBROWSER_H__
#define __WUNDERLANDBROWSER_H__

#include <e32std.h>

// Opens web pages the API links to (links.terms, links.privacy,
// links.copyright) in the phone's own browser (Web, 0x10008D39), standalone:
// this app stays open behind it.
namespace WunderlandBrowser
    {
    // Opens aUrl (absolute, http or https). A running browser gets it as a
    // window-server message ("4 <url>") and comes to the foreground; that
    // needs SwEvent (KErrPermissionDenied without). Otherwise the browser is
    // started with the URL. Leaves KErrNotFound if there's no browser.
    void OpenUrlL(const TDesC& aUrl);
    }

#endif // __WUNDERLANDBROWSER_H__
