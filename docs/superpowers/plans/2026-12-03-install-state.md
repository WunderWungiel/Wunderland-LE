# Item Page Install State Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The item page shows whether the entry is installed (SIS registry, by the store's `uid`) and whether the
store has an update (`POST /updates`), with an Open / Update / Download button to match; Open launches the app.

**Architecture:** A small non-UI helper (`WunderlandInstalled`) wraps the SIS registry and app launching. The item
page gets an install state and draws text and button from it. The container ties them together: registry check
when the details arrive, one queued `POST /updates` when installed, and the button's action.

**Tech Stack:** Symbian C++ (S60 3rd Ed. MR / 9.1 SDK, GCCE), Avkon, `sisregistryclient` (Swi), `apgrfx` (RApaLsSession).

**Spec:** `docs/superpowers/specs/2026-12-03-install-state-design.md`

## Global Constraints

- Read `.claude/rules/symbian-cpp.md` and `docs/symbian-cpp-docs/AGENTS.md` first; finish with its §4 checklist.
- Runs on Symbian 9.1–9.4; only S60 3rd Ed. (9.1) APIs. Release build: 9.1 SDK, GCCE (`build.bat`).
- Unsigned SIS: user capabilities only. No capability is added by this work (`IsInstalledL(TUid)`, `RSisRegistryEntry::Open/VersionL`, `RApaLsSession::GetAppInfo/StartApp` need none).
- UID3 `0xE4F76EAD` unchanged everywhere.
- Layouts: portrait 240x320, landscape 320x240, touch 360x640; `KEikDynamicLayoutVariantSwitch` re-layout.
- Texts, verbatim: `Not installed`, `Installed`, `Update available`, `Different version available`; buttons `Download`, `Open`, `Update`.
- Installed version sent to the server as `%d.%02d(%d)` of `TVersion` major/minor/build (`2.09(0)`).
- `POST /updates` with this one UID, no platform filter.
- No git commits until the user confirms the build runs on a device (AGENTS.md). After every change, rebuild the release SIS with the 9.1 SDK and report errors/warnings from our files (see memory: `build.bat` can say "Done" with a stale SIS — check the log for link errors).

## Facts established during planning

- The 9.1 SDK has no Swi header and no ARMV5 `sisregistryclient.dso`. The Symbian^3 one is at
  `C:\QtSDK\Symbian\SDKs\Symbian3Qt474\epoc32\release\armv5\lib\sisregistryclient{000a0000}.dso`
  (links as `sisregistryclient{000a0000}[10202dcb].dll`). Its export table is frozen-and-appended (keeps an
  `absent_export_54` placeholder; newer exports such as `RegistryFilesL` are at the end), and the five functions
  we use sit in the original block:

  | Ordinal | Symbol |
  |---|---|
  | 38 | `_ZN3Swi17RSisRegistryEntry4OpenERNS_19RSisRegistrySessionE4TUid` |
  | 41 | `_ZN3Swi17RSisRegistryEntry5CloseEv` |
  | 49 | `_ZN3Swi17RSisRegistryEntry8VersionLEv` |
  | 71 | `_ZN3Swi19RSisRegistrySession12IsInstalledLE4TUid` |
  | 77 | `_ZN3Swi19RSisRegistrySession7ConnectEv` |

- The Symbian^3 Swi headers pull in USIF/`sispackagetrust.h`, so we declare only what we call, in our own header,
  with the exact class/namespace/signatures so the mangled names match. `RSisRegistrySession` adds no data
  members and doesn't override `Close()` (use `RSessionBase::Close`).
- `CWunderlandApiClient::StartUpdatesL(const TDesC& aPlatform, const RArray<TWunderlandInstalledApp>&)` and
  `TWunderlandUpdate` (`HasContent`, `Comparison`, `UpdateAvailable`) exist; the response is a `data` array,
  read with `TWunderlandUpdate(aResponse.ItemAt(0))`. `TWunderlandContent::UidValue(TUint32&)` parses `uid`.
- The container runs one API request at a time: `StartNextRequest()` calls `LoadItem()` first; responses arrive
  in a `switch (aResponse.Request())` (see `EWunderlandApiContent` → `ItemLoadedL`).

## Review Focus

1. Opening another item (or Back) while `POST /updates` is pending: the late response must not change the new
   item's button. → Task 3 Step 4 (device check B).
2. Long state text on narrow screens ("Different version available" on 240 px): must stack under/over the button,
   not overlap or clip the button. → Task 2 Step 4 (device check on N95 portrait).
3. Store `uid` in lowercase hex (`0x2001c3a2`) or malformed (`2001C3A2`, `0x123`): lowercase works, malformed
   behaves like no UID. → Task 3 Step 4 (check C).
4. Registry server error / `IsInstalledL` leave: page shows Not installed / Download, never a panic. → Task 1
   Step 2 (`Find` traps everything).
5. Installed package with no registered app (library/server UID): state "Installed", no button, and the d-pad
   goes straight to the description / related items. → Task 2 Step 1 and Task 3 Step 4 (check D).

---

### Task 1: Registry access and build plumbing

**Files:**
- Create: `lib/sisregistryclient.dso` (byte copy of the Symbian^3 `sisregistryclient{000a0000}.dso`)
- Create: `inc/WunderlandSisRegistry.h`
- Create: `inc/WunderlandInstalled.h`, `src/WunderlandInstalled.cpp`
- Modify: `group/Wunderland.mmp` (SOURCE, LIBRARY)
- Modify: `build.bat` (`:abld` copies the dso into the SDK before building)
- Modify: `AGENTS.md` Layout section (`lib/` line)

**Interfaces:**
- Produces:
  - `namespace WunderlandInstalled`:
    - `TInt Find(TUint32 aUid, TDes& aVersion);` — `KErrNone` and `aVersion` = `"%d.%02d(%d)"` if the package is
      installed; `KErrNotFound` if not; any error (connect failure, leave) is returned, never leaves. `aVersion`
      is at least `TBuf<KMaxVersionText>`, `const TInt KMaxVersionText = 16;` in the header.
    - `TBool CanOpen(TUint32 aUid);` — `RApaLsSession::GetAppInfo` finds an app with that UID; EFalse on any error.
    - `void OpenL(TUint32 aUid);` — foreground the running task (`TApaTaskList::FindApp` → `BringToForeground`)
      or start it (`RApaLsSession::GetAppInfo` for the path → `CApaCommandLine` with `EApaCommandRun` → `StartApp`).

- [ ] **Step 1: Write `inc/WunderlandSisRegistry.h`**

  Declarations only, no includes beyond `<e32std.h>`: `namespace Swi { class RSisRegistrySession : public
  RSessionBase { public: IMPORT_C TInt Connect(); IMPORT_C TBool IsInstalledL(TUid aUid); };
  class RSisRegistryEntry : public RSubSessionBase { public: IMPORT_C TInt Open(RSisRegistrySession& aSession,
  TUid aUid); IMPORT_C void Close(); IMPORT_C TVersion VersionL(); }; }` — signatures exactly as in the table
  above. Comment: why it exists (9.1 SDK has no Swi header), where the real one is, ordinals table.

- [ ] **Step 2: Write `WunderlandInstalled.h/.cpp`** with the interface above. `Find`: connect session
  (`CleanupClosePushL`), `IsInstalledL`, then open the entry and read `VersionL`; the whole body inside one
  `TRAPD`. `OpenL` leaves `KErrNotFound` if no app.

- [ ] **Step 3: Plumbing.** `lib/sisregistryclient.dso` copied from the Qt SDK path above. MMP: `SOURCE
  WunderlandInstalled.cpp`, `LIBRARY sisregistryclient.lib apgrfx.lib` (comment: dso from `lib/`, copied into the
  SDK by `build.bat`). `build.bat :abld`, before `bldmake`: copy `%ROOT%lib\sisregistryclient.dso` to both
  `%EPOCROOT%epoc32\release\armv5\lib\sisregistryclient.dso` and `...\sisregistryclient{000a0000}.dso` if
  missing (`|| goto fail`). Nothing for `sbs` (the Qt SDK has it). AGENTS.md: add
  `lib/ — sisregistryclient.dso (missing from the 9.1 SDK; build.bat copies it in)`.

- [ ] **Step 4: Build**

  Run (cmd): the 9.1 env from AGENTS.md, then `C:\Users\WunderWungiel\Documents\Wunderland-LE\build.bat`.
  Expected: no errors/warnings from our files; log has no `undefined reference`. Also `build.bat sbs` (Qt SDK
  env) as compile check, then rebuild with 9.1 so the SIS is shippable. (The helper has no caller yet, so the
  import check is in Task 3.)

### Task 2: Item page install state

**Files:**
- Modify: `inc/WunderlandItemPage.h`, `src/WunderlandItemPage.cpp`

**Interfaces:**
- Produces (public in `CWunderlandItemPage`):
  - `enum TInstallState { EInstallNoUid, EInstallNotInstalled, EInstallInstalled, EInstallUpdate, EInstallDifferent };`
  - `void SetInstallState(TInstallState aState, TBool aCanOpen);` — re-layouts (`Layout()`,
    `iList->HeaderChanged()`), keeps the highlight on the same spot kind if it still exists, else on the
    first spot; redraws.
  - `enum TButton { EButtonNone, EButtonDownload, EButtonOpen, EButtonUpdate };` and `TButton Button() const;`
  - `TBool ButtonHighlighted() const;`
  - `class MWunderlandItemPageObserver { public: virtual void HandleItemButtonL(CWunderlandItemPage::TButton aButton) = 0; };`
    declared before the class (forward-declare the page); `void SetItemObserver(MWunderlandItemPageObserver*)` (not owned).

Mapping (spec table): NoUid → no text, Download; NotInstalled → `Not installed`, Download; Installed + canOpen →
`Installed`, Open; Installed + !canOpen → `Installed`, none; Update → `Update available`, Update; Different →
`Different version available`, Update. (Update/Different with !canOpen still show Update.)
`ResetL` and `SetContentL` reset to `EInstallNoUid`, canOpen EFalse.

- [ ] **Step 1: Spots by kind, not by index.** `iSpot` becomes a `TSpot` (`ESpotButton` replaces
  `ESpotDownload`, `ESpotMore`, `ESpotNone`); add `TSpot SpotAt(TInt aIndex) const` and
  `TInt SpotIndex(TSpot aSpot) const` (-1 if absent). `SpotCount()` = button present (1/0) + description (1/0).
  `Highlighted()`, `SetHighlighted()`, `SetSpot()`, `SetContentL()`'s default highlight (first spot, if any),
  `HandleHeaderTapL`, and `DrawButton`'s focus test go through them.

- [ ] **Step 2: Text and button from the state.** Replace `KNotInstalled`/`KDownload` uses with
  `StateText()` / `ButtonText()` (private, return `const TDesC&`, `KNullDesC` for none). `Layout()`:
  `iStackedState` from the current texts; no text → button only; no button → text only (height = one text line
  + padding); neither can't happen. `ButtonRect()` empty when no button. `DrawState` draws only what exists.

- [ ] **Step 3: Button action.** `HandleHeaderTapL`: tap in `ButtonRect()` highlights the button and calls
  `iItemObserver->HandleItemButtonL(Button())` (if set). Update header comment block (the class comment's
  "Download ... do nothing yet") to describe states and the observer.

- [ ] **Step 4: Build** as Task 1 Step 4. Expected: clean. Device checks after Task 3.

### Task 3: Container wiring

**Files:**
- Modify: `inc/WunderlandContainer.h`, `src/WunderlandContainer.cpp`

**Interfaces:**
- Consumes: `WunderlandInstalled::Find/CanOpen/OpenL`, `KMaxVersionText` (Task 1);
  `CWunderlandItemPage::SetInstallState/Button/ButtonHighlighted/SetItemObserver`, `MWunderlandItemPageObserver` (Task 2);
  `CWunderlandApiClient::StartUpdatesL`, `TWunderlandUpdate`, `TWunderlandInstalledApp`.
- Container implements `MWunderlandItemPageObserver`.

New members: `TUint32 iItemUid; TBool iItemCanOpen; TBuf<KMaxVersionText> iItemVersion; TInt iUpdateWanted;
TInt iUpdateLoading;` (item ids, 0 = none; same pattern as `iItemWanted`/`iItemLoading`).

- [ ] **Step 1: Check on load.** In `ItemLoadedL`, after `SetContentL`: `UidValue` fails → `EInstallNoUid`.
  Else `Find` → `KErrNone`: `iItemCanOpen = CanOpen(uid)`, `SetInstallState(EInstallInstalled, iItemCanOpen)`,
  `iUpdateWanted = aId`; anything else → `EInstallNotInstalled`. Wherever the item page is reset/closed (where
  `iItemWanted` is cleared), clear `iUpdateWanted`.

- [ ] **Step 2: The request.** `LoadUpdate()` (like `LoadItem()`), called in `StartNextRequest()` right after
  `LoadItem()`: if `iUpdateWanted > 0`, idle, and `iUpdateWanted == ItemId()`, build a one-entry
  `RArray<TWunderlandInstalledApp>` (`CleanupClosePushL`) and `StartUpdatesL(KNullDesC, apps)`; set
  `iUpdateLoading`. Errors leave the state as is (Installed / Open).
  Response `case EWunderlandApiUpdates`: take `iUpdateLoading`, clear it; ignore if `!= ItemId()` or error;
  `TWunderlandUpdate u(aResponse.ItemAt(0))` (NULL → ignore); `u.UpdateAvailable()` → numeric:
  `EInstallUpdate`, string: `EInstallDifferent`; else unchanged.

- [ ] **Step 3: The button.** `HandleItemButtonL(TButton)`: `EButtonOpen` → `TRAPD(err, WunderlandInstalled::OpenL(iItemUid))`,
  on error `iEikonEnv->HandleError(err)`; Download/Update: nothing yet. Item page `EKeyOK`/`EKeyEnter`: if
  `iItemPage->ButtonHighlighted()` → `HandleItemButtonL(iItemPage->Button())`, else open the related item as now.
  Update the key-handling comment. `SetItemObserver(this)` where the item page is created.

- [ ] **Step 4: Build, check imports, then device checks.** Build as Task 1 Step 4. Then
  `elftran -dump i` on the built GCCE UREL exe (`epoc32\release\gcce\urel\`, the MMP's TARGET). Expected:
  imports from `sisregistryclient{000a0000}[10202dcb].dll` with ordinals only from {38, 41, 49, 71, 77} (all five
  if every function is called). Ask the user to
  install `sis\WunderlandLE.sis` and check, on the N95 and E52 first (the ordinal risk), then the Omnia HD:
  - A. The app starts at all (if not: the ordinals are wrong; stop and report).
  - B. An installed store app with a newer store version → `Update available` / Update; open another item
    quickly / press Back while it loads → no wrong button.
  - C. An item installed and up to date → `Installed` / Open; Open launches it, and again when it's running
    (foreground). Not installed → `Not installed` / Download. No UID → just Download.
  - D. A library-only package, if one is in the store and installed → `Installed`, no button, d-pad goes
    straight to the description / related items.
  - E. N95 portrait and E52 landscape: long state text stacks with the button, nothing clipped.

- [ ] **Step 5: Docs and checklist.** AGENTS.md Store API paragraph: replace "Install state is a placeholder;
  Download ... do nothing yet" with the real behavior (SIS registry by `uid`, `POST /updates`, Open launches;
  Download/Update do nothing yet). Run `docs/symbian-cpp-docs/AGENTS.md` §4 checklist. Commit only after the
  user confirms the device checks (spec + plan + code in one commit).
