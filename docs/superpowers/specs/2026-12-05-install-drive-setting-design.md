# Install drive setting — design (short)

**Why:** downloads and silent installs always go to the drive Wunderland is on. Users with
both mass memory and a memory card (5800, Omnia HD, N95 8GB) want to pick, and big games
shouldn't fill C:.

**Goals**
- Account → Settings opens a full-screen Settings page (light grey "Settings" header, like
  the sign-in page) with one row: "Install to" and its current value under it.
- OK / tap on the row: a list query with the choices *Ask every time*, then each drive that
  exists — Phone memory (C:), Mass memory (internal, non-removable, not C:), Memory card
  (removable) — each with its letter.
- Default (no saved setting): the drive Wunderland is installed on (C: if that's Z:).
- Saved in `C:\private\E4F76EAD\settings.dat` (always C:).
- On Download / Update: the target drive is the setting; if it's *Ask every time*, or the
  chosen drive isn't there now (card out), a list query of the available drives with free
  space ("Memory card – 1.2 GB free"). Cancel there cancels the download.
- Free space: when `download.size` is known and the drive has less than 2 × size free, a
  query says so and offers to choose another drive (the same list). Unknown size
  (`external`): no check.
- The file downloads into `<drive>:\private\E4F76EAD\downloads\` and the silent install's
  `iDrive` is that drive.
- At start-up, leftover downloads are deleted on every drive.

**Non-goals:** other settings, per-item drive memory, picking PKG options, ZIP/JAR/N-Gage.

**Approaches**
1. *Picked:* one setting whose choices include "Ask every time". One control, no
   contradictory combination.
2. A drive setting plus an "Always ask" checkbox — the drive would only preselect the
   dialog; two controls for one decision.
3. Avkon `CAknSettingItemList` view — a native look, but the rest of the app is custom-drawn
   pages inside one container; a second view architecture for one row isn't worth it.

**Constraints:** S60 3rd Ed. (9.1) APIs only: no `DriveInfo` (9.2+); drives classified with
`RFs::DriveList` / `RFs::Drive` attributes (`KDriveAttRemovable`, `KDriveAttRom`,
`KDriveAttInternal`) and free space from `RFs::Volume`. The app may create its own private
folder on any drive (`RFs::CreatePrivatePath`).

**Left to the builder:** class split, exact strings, how the page draws (reuse the form
page's header drawing).
