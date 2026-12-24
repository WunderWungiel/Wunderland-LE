# WunderlandLE — native Symbian client for Wunderland Store

Native S60 3rd/5th Edition (Symbian 9.1–9.4) client for Wunderland Store (https://ovi.wunderwungiel.pl,
server: https://github.com/WunderWungiel/Wunderland-Store).

## Store API
The store has a JSON API (v1). **Before any API work, read its documentation from the server repo:
`docs/api.md` in https://github.com/WunderWungiel/Wunderland-Store** (raw:
https://raw.githubusercontent.com/WunderWungiel/Wunderland-Store/master/docs/api.md). It's the only spec;
don't guess endpoints, fields or error codes. The client is `CWunderlandApiClient` (`inc/WunderlandApiClient.h`),
with typed views in `inc/WunderlandApiTypes.h`.
- From the API: the Home list (`links.latest` of `GET /`, page by page), the content types
  (Categories tab), each type's categories (content type page), a category's or type's entries
  (`GET /content?category=` / `?type=`, page by page, `CWunderlandContentListPage`) and the search
  results (`GET /content?q=`, page by page). All entry lists show icons (`icon_url`, PNG, fetched through
  `StartFileL` and decoded/scaled by `CWunderlandIconLoader`).
- Sorting: over an entry list or the search results the Options menu has "Sort by" (only there), a
  list query (`R_WUNDERLAND_SORT_QUERY`, `CWunderlandContainer::SortListL`) of Recently updated
  (`sort=updated_at&order=desc`, the default), Newest (`created_at`, desc), Name A–Z (`title`, asc)
  and Top rated (`rating`, desc), the current one highlighted. One order for both kinds of list;
  Home keeps `links.latest`'s. A new order is saved (`WunderlandSettings::ListSort`, in
  `settings.dat` version 3; versions 1 and 2 still read) and the open list loads again from its
  first page; a page of the old order still on the way is cancelled first.
- An entry opens its item page (`CWunderlandItemPage`): details from `GET /content/{id}` (icon and
  JPEG screenshots through the same icon loader), related items from `GET /content/{id}/related`.
  Install state: the SIS registry by the entry's `uid` (`WunderlandInstalled`, declarations in
  `inc/WunderlandSisRegistry.h`), then `POST /updates` for that one UID if installed; the button is
  Download / Open / Update to match, and Open launches (or foregrounds) the app. The screenshot row
  scrolls sideways (d-pad Left/Right with a frame, or touch drag); OK or a tap opens the screenshot
  full-screen (`CWunderlandScreenshotViewer`, loaded at screen size by its own icon loader;
  Left/Right or a swipe for the others, Back returns). Download and Update fetch `download.url`
  (`GET /content/{id}/download`, redirect followed) into `<drive>:\private\E4F76EAD\downloads\` in the
  background (the drive: the "Install to" setting; "Ask every time" or a drive that isn't in the
  phone now gets a native list query of the drives with free space, `WunderlandDrives::ChooseL`; with a
  known `download.size` and less than twice that free, a query offers another drive; external
  files aren't checked; leftovers in `downloads\` are deleted on every drive at start-up;
  `CWunderlandDownloader`, its own HTTP session attached to the open connection): the
  item page's box shows "Starting download", then "Downloading" with a bar filled in the buttons'
  blue, and the button becomes Cancel; leaving the page doesn't stop it, and the item shows it again
  when opened. One at a time (another Download gets a note). Then a SIS is installed silently
  (`SwiUI::RSWInstSilentLauncher`, TrustedUI; the box says "Installing", its bar full of light stripes moving
  right, redrawn alone on a timer): no
  questions, unsigned packages and their capabilities allowed, onto the same drive; once it succeeds a
  "<name> installed" note says so (an item without a `uid` shows nothing else). The
  9.1 SDK has neither its header nor its import library: `inc/WunderlandSwInst.h` declares what
  we use, and `lib/swinstcli.dso` is made by `elf2e32` from `lib/swinstcliu.def` (the frozen EABI
  def from the Symbian Foundation sources); build.bat copies it into the SDK, and the Qt SDK
  doesn't have it either. If the silent install can't start or fails (the installer then
  shows its own error), or the file isn't a SIS, the system installer opens embedded through
  `CDocumentHandler` (`CWunderlandInstaller`). On Belle (808 PureView, FP2) every store package
  tried (6 apps) ends in -46 (`KErrPermissionDenied`), so there it's always the installer with questions.
  Ruled out on 2026-12-05: TrustedUI (held), file handle vs path (`SilentInstall` by name, as SIStore
  does), the whole `TInstallOptions` vs without `iUpgradeData`, and SIStore's capabilities
  (+WriteDeviceData, ReadUserData, WriteUserData, UserEnvironment). Likely cause, unproven: the
  packages' signatures expired (Nokia / Symbian Signed, 2016-2017) and a silent install can't accept
  that; a test with the phone's date set back would tell. Once it's over the file is deleted and the
  install state is read again. The item page's Options menu adds Download (only with a file and no
  download running) and Web page (only with `links.web`). Download is the same download (drive, space
  check: the file's size, progress, Cancel) without the install: the finished file moves from
  `downloads\` to `download\` under the drive's user root (`C:\Data\download\`, from
  `PathInfo::PhoneMemoryRootPath`; `E:\download\` on other drives) (`RFs::Replace`, an older copy of the same name replaced) and a
  note says where. Web page opens `links.web` in the standalone browser like the legal pages.
  Send (after Web page, only with `links.web`) is the system's own: `CSendUi::AddSendMenuItemL` adds
  the item with its translated label, `ShowQueryAndSendL` asks for the service and opens its editor
  embedded, with the item's name as subject and the name and link as text. Services for
  files (Bluetooth, infrared, postcard, audio message, MMS upload) are left out by UID. Don't filter
  with `ESupportsBodyText`: since FP2 SMS and MMS are one "Message" service that doesn't report it, and
  with no service left the list silently doesn't open (seen on the E52). `CSendUi` is slow to create: made
  when an item page's menu first opens (`CWunderlandAppUi::AddSendItemL`); if it can't be, the menu
  opens without Send.
  Uninstall (Options menu, over an installed item's page or the My stuff page's highlighted row;
  never Wunderland Store itself, and not while a download, install or uninstall runs) opens the
  installer's own uninstall (`CWunderlandUninstaller`: `SwiUI::RSWInstLauncher::Connect` /
  `Uninstall` with `x-epoc/x-sisx-app`, ordinals 14, 23, 25 of `lib/swinstcliu.def`; no capability):
  it asks "Remove ...?", shows its progress and errors. Then My stuff reloads and the item page reads
  the install state again. My stuff rows know their package UID (`CEntry::iUid`, `mystuff.dat`
  version 2; a version 1 list still reads, with no Uninstall until it's reloaded) and their install
  time (`CEntry::iInstalled`, version 3, UTC): the registry's `TrustTimeStampL`, ordinal 152, looked up
  at run time (`RLibrary`) so a phone without it still starts the app and only loses the order. The description shows five lines; only when it's cut does ">>" show and the description
  take the highlight: OK or a tap opens the whole text (`CWunderlandDescriptionPage`, over the item page
  like the screenshot viewer: the item's name as header, a "Description" heading, a white box; line
  breaks kept; Up/Down or a drag scroll it, Back returns). OK or a tap on the reviews row opens
  `CWunderlandReviewsPage`, with five stars, an optional multiline public review field and a
  Submit button above the paginated published reviews. Left/Right, 1-5 or a tap/drag on the
  stars chooses them (beside them only highlights the row). Signed in, `GET /content/{id}/rating` fills in the user's stars and review text.
  Submit sends `PUT /content/{id}/rating` (`StartRateL`, as `POST` + `X-HTTP-Method-Override`)
  under a wait note. Text goes in `review_text` only when edited. Clearing it keeps the stars.
  The page stays open, updates the average and reloads the published reviews from page one.
  Signed out, Submit asks the user to sign in. With a saved rating of the user's (the server's,
  not stars picked but not submitted) the Options menu has "Delete rating": a Yes/No query, then
  `DELETE /content/{id}/rating` (`StartDeleteRatingL`, as `POST` + `X-HTTP-Method-Override`) under
  a "Deleting" wait note; stars and field empty, the average updated, the published reviews
  reloaded, a "Rating deleted" note. Closing the page cancels it like the rating.
- The fourth tab, Account (`CWunderlandAccountPage`): a dark grey sign-in panel ("Sign in or
  register" button) above a list in the Categories style; the
  page is a `CWunderlandCategoryList` with the panel as its scrolling header. The list has two
  sections (`AppendHeadingL`): "My stuff", then "My account". My stuff is every installed package
  the store has (`CWunderlandMyStuff`): the SIS registry's `InstalledUidsL` (ordinal 74, declared
  in `WunderlandSisRegistry.h`; needs ReadUserData) with each version, sent to `POST /updates` in batches of 100 with
  the platform; entries with `content` are kept. Loaded in the background once Home's first page
  is in (an idle `CAsyncCallBack`, after its redraw; or when the Account tab is opened first; opening
  the tab after a failure retries), and again after an install and a new "Show apps for"; a reload
  keeps the old rows until it's done. The registry is read 8 packages per step of a `CIdle` (idle
  priority, so keys, redraws and the network go first); the batches take the shared client only
  after everything else (list pages, categories, icons), unless the Account tab or the My stuff page
  is showing. The last list is kept in `C:\private\E4F76EAD\mystuff.dat`
  with its platform ID (`CWunderlandMyStuff::SaveL`/`Load`) and shown at start-up until the load
  replaces it.
  Order: Wunderland Store itself first if it has an update, then updates (`numeric`), then
  "Other version" (`string` comparison), then the rest, by title. "Other version" counts as an
  update everywhere. With updates, an "Updates (n)" row with the large update sign comes above the
  "My stuff" heading and opens the Updates page: the My stuff page with only the updates
  (`iStuffUpdatesOnly`; they're the list's first rows, so row numbers are the same). The tab shows
  the three most recently installed apps (`RecentAt`; fewer if there are fewer), without "»",
  an update with the update sign (`WunderlandDraw::DrawUpdateBadge`: a blue square frame
  with an arrow into it from its top right corner, drawn with `DrawRect` rows because `DrawPolygon`
  leaves a gap to the frame) on the right; then "See all", which opens the My stuff
  page (a `CWunderlandContentListPage`, Options / Back): every app with its icon, an update's
  subtitle "Update: <version>" or "Other version: <version>" and the update sign in the row's top
  right corner. Before the first load ends,
  one status row instead ("Loading...", a failure that retries when opened, "No store apps
  installed"). Any app row opens its item page. Then "My account": My ratings, My devices and Change password
  (signed in only), Settings, Terms of use, Privacy policy, Copyright. My ratings opens a `CWunderlandContentListPage`
  ("My ratings", Options / Back, its own icon loader and feed) of `GET /me/ratings`
  (`StartMyRatingsL`, page by page, `TWunderlandMyRating`): each rated item's icon, title and the
  user's own stars, subtitle "Review hidden by a moderator", "With review" or the category; none:
  "You haven't rated anything yet". Loaded again from page one each time it opens. A row opens its
  item page; Back returns to the same row, reloaded first if a rating was submitted or deleted
  meanwhile. The Options menu's "Delete rating" (with a row highlighted) deletes that row's rating
  as on the Reviews page (query, "Deleting", "Rating deleted"); the list reloads with the highlight
  on the same index (the last row if fewer are left, none if empty). Signing out (or a
  `401 invalid_token`) closes it back to the Account tab and stops its loads; an item page opened
  from it then returns to the Account tab. My devices opens a `CWunderlandChoicePage` in its plain
  look (`SetChoiceMode(EFalse)`: no "»", no dot; "My devices" header, "Signed in on" heading;
  softkeys Select / Back) of `GET /me/tokens` (`StartTokensL`, `TWunderlandToken`), loaded again
  each time it opens, "Loading..." meanwhile: a row per device in the server's order (most
  recently used first), its `device_name` ("Unknown device" if none) and on the right "This
  phone" for `current`, else `last_used_at` in local time ("4 Dec 2026", English month names). A
  failure: "Loading failed. Select to retry" (Select, OK, Down or a tap retries). OK, Select or a
  tap on this phone: "Sign out of this phone?", then the usual Sign out. On another device: "Sign
  out <device>?", then `DELETE /me/tokens/{id}` (`StartRevokeTokenL`, as `POST` +
  `X-HTTP-Method-Override`) under a "Signing out" wait note (Cancel stops it), a "<device> signed
  out" note and the list again (the highlight on the same row); `404` (already gone): the list
  again, no note. Signing out (or a `401 invalid_token`) closes the page. Change password opens a `CWunderlandFormPage`
  (`EFormChangePassword`, "Change password" header): Current password, New password and Confirm
  new password fields; softkeys Change / Cancel (back to the Account tab on that row, the fields
  emptied). The phone checks first, each a note with nothing sent: all three filled ("Fill in all
  three fields."), new = confirm ("The new passwords don't match."), new at most 72 bytes in UTF-8
  (the sign-up note). Then `POST /me/password` (`StartChangePasswordL`) under a "Changing
  password" wait note (Cancel stops it); the copies are wiped (`FillZ`) once sent. Success: the
  page closes, "Password changed." or "... Signed out on n other device(s)." (`revoked_sessions`);
  this phone's token keeps working. `401 invalid_credentials`: "The current password is wrong.",
  the page stays with the Current field emptied and edited, the user stays signed in. `400`:
  "Check the new password."; others "Can't change the password now..." or the no-connection note.
  Signing out (or a `401 invalid_token`) closes the page. The button opens the
  sign-in page (a `CWunderlandFormPage`, full-screen, "Account" header): a grey "Create a Wunderland
  account" button, E-mail (`CEikEdwin`) and Password (`CEikSecretEditor`) fields, an underlined
  "Forgot your password?" link; softkeys Sign in / Cancel. The button opens the sign-up page (the
  same class, "Sign up" header): Username, E-mail and Password fields, the web store's terms
  line and "Terms of use" / "Privacy policy" links under it; softkeys Sign up / Cancel (back to
  the sign-in page). Sign in: `POST /auth/token` (`CWunderlandApiClient::StartLoginL`) with the
  e-mail, password and `device_name` ("<manufacturer> <model>" from `CTelephony::GetPhoneId`,
  which needs ReadDeviceData; `Z:\resource\versions\model.txt` as the fallback,
  `CWunderlandDeviceName`) under a "Signing in" wait note (Cancel stops it); errors by
  `error.code`. The token and username are kept in `C:\private\E4F76EAD\account.dat`
  (`WunderlandAccountStore`; always C:, never a memory card); the client then sends `Authorization: Bearer` with every API
  request (not files, not the login). Signed in, the panel shows only "Signed in as
  **username**" and the list ends with "Sign out". At start-up a kept token is checked with
  `GET /me` before any other request; a `401 invalid_token` to any request carrying the token drops it and
  signs out with a note. Sign out forgets the token at once and sends `DELETE /auth/token`
  (as `POST` + `X-HTTP-Method-Override`) in the background. Sign up: the phone checks the store's
  rules first (username 7+ ASCII letters and digits, password at most 72 bytes in UTF-8), then
  `POST /auth/register` (`StartRegisterL`, no token) under a "Creating account" wait note; errors by
  `error.code` with `details.parameter` / `details.field` (`ErrorField()`). On success no one is signed
  in: the sign-up page closes, the sign-in page gets the e-mail, and a message query (shown from a
  `CAsyncCallBack`, not inside the API callback) says to open the link in the e-mail within 24 hours.
  Forgot your password: the sign-in page's link sends the E-mail field's address to
  `POST /auth/password-reset` (`StartPasswordResetL`, no token) under a "Sending" wait note; the
  answer is the same whether or not the address has an account, so a message query (again from a
  `CAsyncCallBack`) gives the API's wording ("If an account with that e-mail address exists...").
  The new password is chosen on the web page the e-mail links to; that signs the account out
  everywhere, which reaches the phone as `401 invalid_token`.
- Settings (Account list): `CWunderlandSettingsPage`, full-screen, a "Settings" header and two rows,
  "Install to" and "Show apps for", each with its value under it; softkeys Select / Back. OK, Select or a tap opens its
  choices over it (`CWunderlandChoicePage`, full-screen: the setting's name as header, then a
  `CWunderlandCategoryList` in its choice look: no "»", a dot on the saved value); picking one
  saves it and returns, Back keeps the old one. "Install to" choices, each drive with its free
  space right-aligned: "Ask every time", then the drives (`WunderlandDrives`: Phone memory C:, Mass memory
  for internal non-removable drives, Memory card for removable ones; ROM, RAM disks, locked and
  write-protected drives left out; S60 3rd Ed. has no `DriveInfo`, so `RFs::Drive` attributes).
  Default: the app's own drive (C: if Z:). Kept in `C:\private\E4F76EAD\settings.dat`
  (`WunderlandSettings`, always C:).
- Platform filter: the store tags an item with every platform it runs on (none: all platforms) and
  matches exactly, so the app sends only one platform: `?platform=` on the Home list, content lists,
  search, categories and related items, and `platform` in `POST /updates`. "Show apps for" picks it:
  "This phone" (the default), S60 3rd Edition, S60 5th Edition, Symbian^3 or All platforms (no
  filter). This phone is `WunderlandPlatform::Detect`: the highest `Z:\system\install\Series60vX.Y.sis`
  stub (3.x `s60v3`, 5.0-5.1 `s60v5`, 5.2 and later `symbian3`; none: all platforms); no capability.
  Kept in `settings.dat` (file version 3, which adds the list sort; versions 1 and 2 still read). A new choice reloads Home and
  makes the categories load again.
- Legal pages: `links.terms`, `links.privacy` and `links.copyright` of `GET /` (kept when Home
  reads it at start-up) open in the phone's standalone browser (Web, `0x10008D39`;
  `WunderlandBrowser::OpenUrlL`): a running browser gets "4 <url>" as a `TApaTask::SendMessage`
  and is brought forward (that needs `SwEvent`: `KErrPermissionDenied` without, and starting it
  again with "4 <url>" only brings it forward on its own page); otherwise it's started with
  `RApaLsSession::StartDocument("4 <url>", uid)`. The app stays open behind it. They come from
  the Account list and the sign-up page's links. They're never shown inside the app: the web
  copy is the current one.
- Links use the web store's own paths (`TWunderlandLink`): `wunderland://item/<id>` opens that item,
  `wunderland://content/<type>` (`apps`) all of a content type's entries,
  `wunderland://content/<type>?category_id=<id>` a category's, `wunderland://content/<type>/browse` the
  type's categories (`wunderland:` without `//` too; letters in any case, one trailing `/` allowed, ids
  decimal, 1 to 2147483647; other parameters ignored). Any other `wunderland:` link only starts the app or brings it forward. The scheme handler is an ECom
  plug-in in the same SIS (`WunderlandScheme.mmp`, `CWunderlandSchemeHandler`: interface `0x101F8534`,
  DLL UID `0xE4F76EAE`, implementation `0xE4F76EAF`, `default_data` "wunderland"). The browser loads
  it, so it has `ALL -TCB` to cover the browser's capabilities; `CSchemeHandler` is declared in our
  header because the 9.1 SDK has none (don't change its members or their order). It hands the link
  over: to a running app with `TApaTask::SendMessage` (UID 0, `HandleMessageL`), otherwise as the command
  line's tail (`ProcessCommandParametersL`). While a menu, query or wait note is open the link waits
  (`CWunderlandAppUi::iLinkTimer`, twice a second; a newer link replaces it).
  `CWunderlandContainer::OpenLinkedItemL` opens the item over a tab, a list or another item, and Back
  returns there; a full-screen screenshot, description or reviews close first; a content type
  page, Settings, My devices or a form closes, and Back then goes to Home. The item page's header is
  empty until the details arrive. A content link (`OpenLinkedContentL`) closes every page and opens its
  own over the Categories tab as if browsed there: Back goes from a list to its type's categories (if
  it has them), then to the tab. It waits on the tab for the content types if they aren't loaded
  (dropped if the user goes elsewhere); an unknown type leaves the tab. A category's list is titled with
  the type's name until the type's categories arrive (and stays so if the category isn't among them). Any web page can send a link: it may only open a page, never
  download, install or change anything.
- Softkeys follow S60: Avkon's own sets wherever they fit, so the labels come translated. The tabs
  are Options / Exit, a page with a menu Options / Back (`R_AVKON_SOFTKEYS_OPTIONS_BACK`), a page
  whose left key does one thing Select / Back. Own labels only on forms with one action (Sign in,
  Sign up, Change / Cancel).

**Read `.claude/rules/symbian-cpp.md` and `docs/symbian-cpp-docs/AGENTS.md` before touching code.**

## Layout
- `group/` — `bld.inf`, `Wunderland.mmp`, `WunderlandScheme.mmp` (the link plug-in), `Wunderland_icons.mk` (SVG → MIF; 9.1 SDK mifconv has no `/X`)
- `inc/`, `src/` — Avkon app: Application → Document → AppUi → Container
- `data/` — `WunderlandLE_0xE4F76EAD.rss` (main) and `_reg.rss` (menu registration);
  `WunderlandScheme_0xE4F76EAE.rss` (the plug-in's ECom registration)
- `gfx/` — SVG-Tiny app icon
- `sis/` — `WunderlandLE.pkg` (packaged unsigned)
- `lib/` — `sisregistryclient.dso` and `swinstcli.dso` (missing from the 9.1 SDK; build.bat copies
  them in), and `swinstcliu.def`, which `swinstcli.dso` is made from
- `docs/symbian-cpp-docs/` — documentation submodule
- `README.md`, `LICENSE` (GPL-3.0-or-later). A new source or build file starts with the two `SPDX-`
  comment lines the others have.

## Build
From an SDK command prompt (`EPOCROOT` set, project on the same drive as the SDK):
- `build.bat` — `bldmake`/`abld` GCCE UREL + makesis → unsigned `sis\WunderlandLE.sis` (release)
- `build.bat sbs` — Raptor build with the Qt SDK's Symbian^3 SDK (compile check only, don't ship)
- `build.bat clean`

Qt SDK env for the compile check: `call C:\QtSDK\Symbian\SDKs\Symbian3Qt474\env.bat`

**After every code/resource/build change, rebuild the release SIS** with the 9.1 SDK and report the
result (errors/warnings from our files; SDK-header warnings are noise). Environment from a plain shell:
```bat
set EPOCROOT=\Symbian\9.1\S60_3rd\
set PATH=C:\Perl\bin;C:\Program Files (x86)\Common Files\Symbian\Tools;C:\Symbian\9.1\S60_3rd\epoc32\tools;C:\Program Files (x86)\CSL Arm Toolchain\bin;%PATH%
build.bat
```
Call `build.bat` by its full path from `cmd /c`. A `build.bat sbs` run overwrites `sis\WunderlandLE.sis`
with a non-shippable binary, so always finish with the 9.1 build.

## Git
Don't commit until the user confirms a change builds and runs on a device.
