# Install drive setting Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Account → Settings page with an "Install to" setting (Ask every time / each drive); downloads and silent installs go to that drive, with a free-space check.

**Architecture:** Two small helper namespaces — `WunderlandDrives` (list/classify drives, free space, the drive list query) and `WunderlandSettings` (the settings file). A new full-screen `CWunderlandSettingsPage` overlay in the container. `CWunderlandInstaller::StartL` takes the item's size and resolves the target drive itself (after the existing "external" question), then downloads to `<drive>:\private\E4F76EAD\downloads\` and sets `iDrive`.

**Tech Stack:** Symbian C++ (S60 3rd Ed. 9.1 APIs), Avkon, efsrv (`RFs`), estor (streams), GCCE via `build.bat`.

**Spec:** `docs/superpowers/specs/2026-12-05-install-drive-setting-design.md`

## Global Constraints

- S60 3rd Edition (9.1) APIs only: no `DriveInfo`; classify with `RFs::DriveList` / `RFs::Drive` (`KDriveAttRemovable`, `KDriveAttRom`, `KDriveAttRemote`, `KDriveAttSubsted`, `KMediaAttWriteProtected`), free space from `RFs::Volume`.
- No new capabilities. UID3 `0xE4F76EAD` unchanged.
- Settings file: `C:\private\E4F76EAD\settings.dat`, always C:.
- No unit-test harness exists: each task's check is a clean 9.1 GCCE release build (`build.bat`, log checked for errors — "Done" can hide a link error), then the on-device checks listed. Follow `docs/symbian-cpp-docs/AGENTS.md` §4 before calling a task done.
- No commits until the user confirms it runs on a device (AGENTS.md).
- Strings: "Settings", "Install to", "Ask every time", "Phone memory", "Mass memory", "Memory card"; drive names shown as "Memory card (F:)"; in the drive list with free space as "Memory card (F:) – 1.2 GB free".

## Review Focus

1. **Memory card removed** after choosing it: the download must ask (list of present drives), not fail or write to a missing drive. → Task 4 device check.
2. **Unknown size** (`external`, `size` = `KErrNotFound`): no space check, no "0 bytes needed" note. → Task 4.
3. **Locked / write-protected / ROM drives** (Z:, a locked card, D: RAM disk): never offered. D: (`EMediaRam`) excluded. → Task 1.
4. **Leftover downloads** on a card from a run that died mid-install: deleted at start-up on every listed drive. → Task 4.
5. **Layout switch** (E52 landscape ↔ N95 portrait, Omnia HD touch) with the Settings page open: header and row relayout; tap on the row opens the choice. → Task 3.

---

### Task 1: Drives helper

**Files:**
- Create: `inc/WunderlandDrives.h`, `src/WunderlandDrives.cpp`
- Modify: `group/Wunderland.mmp` (SOURCE), `data/WunderlandLE_0xE4F76EAD.rss` (list query resource)

**Interfaces:**
- Produces:
  ```cpp
  namespace WunderlandDrives {
      enum TKind { EPhone, EMass, ECard };
      struct TDrive { TChar iLetter; TKind iKind; TInt64 iFree; };
      // Writable drives with media present, in letter order: C: is EPhone;
      // KDriveAttRemovable is ECard; other local, internal, non-RAM drives EMass.
      // Excludes ROM, RAM (EMediaRam), remote, substed, write-protected, locked, no media.
      void ListL(RFs& aFs, RArray<TDrive>& aDrives);
      TBool Find(RFs& aFs, TChar aLetter, TDrive& aDrive);   // EFalse: not available now
      void Name(const TDrive& aDrive, TDes& aName);           // "Memory card (F:)"
      TChar AppDrive();   // the exe's drive, C: when Z:
      // List query "Install to" of the drives with free space; aIncludeAsk adds
      // "Ask every time" first (aLetter = 0). EFalse on Cancel. aLetter preselected.
      TBool ChooseL(RFs& aFs, TBool aIncludeAsk, TUint& aLetter);
  }
  ```
- Resource: `r_wunderland_list_query` — `AVKON_LIST_QUERY` with an `AVKON_LIST_QUERY_CONTROL` of type `EAknCtSinglePopupMenuListBox` (single-line) and `R_AVKON_SOFTKEYS_SELECT_CANCEL`. `ChooseL` sets items with `SetItemTextArray` and the header with `SetHeaderTextL`. Free space formatted as "1.2 GB free" / "350 MB free" / "800 kB free" appended after the name with " – ".

- [ ] **Step 1:** Write the header and source; add `SOURCE WunderlandDrives.cpp` to the MMP and the resource to the RSS.
- [ ] **Step 2:** Build: `cmd /c` with the 9.1 env (AGENTS.md) → `build.bat`. Expected: no errors in our files in the log; `sis\WunderlandLE.sis` rebuilt.

### Task 2: Settings file

**Files:**
- Create: `inc/WunderlandSettings.h`, `src/WunderlandSettings.cpp`
- Modify: `group/Wunderland.mmp`

**Interfaces:**
- Consumes: `WunderlandDrives::AppDrive()`.
- Produces:
  ```cpp
  namespace WunderlandSettings {
      const TUint KAskDrive = 0;
      // The saved drive letter (upper case) or KAskDrive; AppDrive() when no file or damaged.
      TUint InstallDrive(RFs& aFs);
      void SetInstallDriveL(RFs& aFs, TUint aDrive);
  }
  ```
- File format: `RFileWriteStream` — `TUint8` version 1, then `TUint32` drive. Path `C:\private\E4F76EAD\settings.dat` built with `RFs::PrivatePath` on C: (`CreatePrivatePath(EDriveC)` before writing), like `WunderlandAccountStore`.

- [ ] **Step 1:** Write it, add to the MMP.
- [ ] **Step 2:** Build as in Task 1. Expected: clean.

### Task 3: Settings page and Account → Settings

**Files:**
- Create: `inc/WunderlandSettingsPage.h`, `src/WunderlandSettingsPage.cpp`
- Modify: `inc/WunderlandContainer.h`, `src/WunderlandContainer.cpp`, `group/Wunderland.mmp`

**Interfaces:**
- Consumes: Task 1, Task 2.
- Produces:
  ```cpp
  // Full screen: WunderlandDraw::DrawPageHeader "Settings", then rounded rows
  // in the Categories style: the label (bold, dark grey) and its value under it
  // (secondary font, grey); highlighted row dark grey with white text.
  class CWunderlandSettingsPage : public CCoeControl, public MWunderlandPage {
  public:
      enum TRow { ERowInstallTo };
      static CWunderlandSettingsPage* NewL(const CCoeControl& aParent);
      void SetInstallToL(const TDesC& aValue);
      // MWunderlandPage; HandlePointerEventL: a tap highlights and reports EEventStateChanged
  };
  ```
- Container: `EOverlaySettings`; `OpenSettingsL()` (from `OpenAccountRowL` `ERowSettings`; softkeys `R_AVKON_SOFTKEYS_SELECT_BACK`; row 0 highlighted; value from `WunderlandSettings::InstallDrive` → "Ask every time" or `WunderlandDrives::Name`, or if that drive isn't there now, the name built from the letter alone), `CloseSettingsL()` (Back, `GoHomeL`; back to `R_AVKON_SOFTKEYS_OPTIONS_EXIT`, Account row Settings highlighted). OK / Select / tap on the row → `WunderlandDrives::ChooseL(fs, ETrue, letter)` → `SetInstallDriveL` → `SetInstallToL`. Add to: Back switch, `GoHomeL`, `SizeChanged`, `ComponentControl`, `OfferKeyEventL` (Up/Down/OK like the content type page), `HandleControlEventL`, the AppUi's Select command if the softkey sends `EAknSoftkeySelect`.

- [ ] **Step 1:** Write the page, wire the container, add to the MMP.
- [ ] **Step 2:** Build. Expected: clean.
- [ ] **Step 3 (device, user):** N95, E52 and Omnia HD: Account → Settings shows the header and "Install to / <drive>"; OK lists Ask every time + present drives with free space; choice sticks after restarting the app; rotate with the page open; tap opens the list on Omnia HD; Back returns to Account.

### Task 4: Installer uses the setting

**Files:**
- Modify: `inc/WunderlandInstaller.h`, `src/WunderlandInstaller.cpp`, `src/WunderlandContainer.cpp` (`StartInstallL` passes `iDownloadSize`), `AGENTS.md` (Install paragraph: drive setting, Settings page no longer "not wired up")

**Interfaces:**
- Consumes: Tasks 1–2.
- Produces: `TBool StartL(const TDesC& aUrl, const TDesC& aFileName, TBool aExternal, TInt aSize);` — `aSize` in bytes or `KErrNotFound`. Returns EFalse when the user cancels any question (external, drive list, space).

- [ ] **Step 1:** In `StartL`, after the external question, resolve the drive:
  1. `d = WunderlandSettings::InstallDrive`; if `KAskDrive` or `!WunderlandDrives::Find(d)` → `ChooseL(fs, EFalse, d)` (Cancel → return EFalse).
  2. If `aSize >= 0` and drive free < `2 * aSize` (TInt64): `CAknQueryDialog` (`R_WUNDERLAND_CONFIRM_QUERY`) "Not enough space on <name>. Choose another memory?" — Yes → `ChooseL(fs, EFalse, d)` (no second check), No → return EFalse.
  3. `iFolder` = `<d>:` + private path + `downloads\`; `iOptions().iDrive = d`. Remove the fixed drive/folder setup from `ConstructL`; there, delete leftovers in `downloads\*` on every drive from `WunderlandDrives::ListL`.
- [ ] **Step 2:** Update the class comment and AGENTS.md.
- [ ] **Step 3:** Build. Expected: clean.
- [ ] **Step 4 (device, user):** install to the card (files under `F:\private\E4F76EAD\downloads\` while downloading, app ends up on the card); Ask every time asks on each Download; card removed with it chosen → asks; a big item on a nearly full drive → space query; an external item → no space query.
