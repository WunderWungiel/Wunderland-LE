# Item page: real install state — design

## Why
The item page's install box always says "Not installed" with a Download button. It should say whether the
entry is on the phone, and offer Open / Update / Download to match.

## What the user sees

| Case | State line | Button |
|---|---|---|
| item has no `uid` (or it doesn't parse) | (none) | Download |
| not installed | Not installed | Download |
| installed, store has nothing newer (or the update check failed) | Installed | Open |
| installed, store version newer (`comparison: "numeric"`) | Update available | Update |
| installed, versions differ but can't be compared (`comparison: "string"`) | Different version available | Update |
| installed but no app registered under that UID (library, server) | Installed | (no button) |

- Open launches the app: brings it to the foreground if it's running, otherwise starts it. Update and Download
  stay no-ops, like Download today.
- With no button the box only holds the state line and the d-pad skips it.

## Approaches (decided)
- **Installed check:** the SIS registry (`Swi::RSisRegistrySession::IsInstalledL(TUid)`, then
  `RSisRegistryEntry::Open` + `VersionL()`) — works on package UIDs and gives the installed version. Rejected:
  `RApaLsSession::GetAppInfo` alone (only GUI apps, no version).
- **Update check:** `POST /updates` with just this item's UID and installed version (`StartUpdatesL` already
  exists). The server's comparison rules stay the only ones; the full update check later reuses this. Rejected:
  comparing on the phone (would duplicate the server's parsing and could disagree with it).

## Design
- **Registry access** in a small helper (new `WunderlandInstalled.h/.cpp`): given a `TUint32` UID, returns
  whether the package is installed and its `TVersion`, formatted `major.minor(build)` with the minor as two
  digits (`2.09(0)`, as the installer shows it). Synchronous, done in `ItemLoadedL` after `SetContentL`;
  any leave counts as "not installed".
- **Open target:** `RApaLsSession::GetAppInfo(uid)` decides whether there's an app to open. Launch through
  `TApaTaskList` (foreground if running) or `RApaLsSession::StartApp` with a `CApaCommandLine`.
- **Update request:** queued in the container like the other item requests (one API client, one request at a
  time), started only when the package is installed, no platform filter (as related items). The response is
  dropped if the item page now shows another item. Until it arrives (or if it fails) the page shows
  Installed / Open.
- **Item page:** the hard-coded `KNotInstalled` becomes an install state (`ENoUid`, `ENotInstalled`,
  `EInstalled`, `EUpdate`, `EDifferent`) plus "has an app to open"; the layout (`iStackedState`, button width)
  is computed from the current texts. A setter updates it and redraws.
- **SDK gap:** the 9.1 SDK has no header or GCCE/ARMV5 import library for `sisregistryclient`. Take the headers
  and `sisregistryclient.dso` from the Symbian^3 SDK (Qt SDK), kept in the project, and make the 9.1 build
  find them. No new capabilities: these calls need none.

## Risks
- **Ordinals.** The `.dso` comes from Symbian^3. If its ordinals for the functions we use differ from 9.1's,
  the whole app fails to load on 9.1–9.4. Must be tested on the N95 (9.2) and E52 (9.3) before anything else
  is trusted; the Omnia HD (9.4) too.
- The store's `uid` is assumed to be the package UID; for most SIS files it's also the app's UID3. If not, the
  state is still right but Open may be missing.

## Non-goals
- Download / Update actions, uninstall.
- Re-checking while the page stays open (it's checked each time an item is opened).
- The full update check across all installed apps.
