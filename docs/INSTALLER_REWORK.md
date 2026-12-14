# Installer, updater and mod install rework

Working note for the installer rework (branch installer-rework). Update the checklist as steps land.

## What fails today and why

Testers on Beta 36 and 36.1 hit errors that stop an install or a mod install:

- The install went to `%LOCALAPPDATA%\Programs\OpenYR`, a folder under AppData that antivirus and sync tools watch closely, and that is
  often on a different drive from the game and from the temp folder.
- Antivirus holds freshly unpacked files open. A plain `MoveFileExW` of the unpacked mod folder then fails with access denied or a
  sharing violation ("Could not put Mental Omega in ...\Mods"). Earlier builds failed with "no mod.ini" when the unpack was half done.
- Moves across drives fail, since a folder cannot be renamed to another volume.
- Each place that moves files (setup, update patch, mod install, content download) had its own call and its own error text, usually
  without the Windows error code and never with the file that blocked it.
- Nothing was logged, so a report from a tester said nothing about where it stopped.

## The new layout (portable)

Everything lives in one OpenYR folder, default `C:\Games\OpenYR` (or `<drive>:\Games\OpenYR` on the chosen drive). Never Program Files,
no administrator rights, no UAC prompt (the setup manifest is `asInvoker`).

    <OpenYR>\OpenYRGame.exe, the launcher, the game files
    <OpenYR>\user\        settings and saves
    <OpenYR>\Mods\        mods
    <OpenYR>\Logs\        install logs and game logs
    <OpenYR>\Staging\     downloads and unpacking, on the same volume as the destination

Only the optional Start Menu and desktop shortcuts and the Apps & Features entry live elsewhere. The player's Yuri's Revenge
folder (Steam, EA, First Decade) is read-only for us: we copy what we need and never write into it. Existing installs in
`%LOCALAPPDATA%\Programs\OpenYR` keep working; the update will offer to move them to the new folder (later step, see checklist).

## The file layer (tools/setup/setup_files.*)

One layer, used by the setup, the updater (launcher_patch) and the mod install (launcher_content):

- Staging on the destination volume, so the last step is a rename.
- Move = `MoveFileExW` with `MOVEFILE_COPY_ALLOWED | MOVEFILE_WRITE_THROUGH`; a folder move that cannot rename falls back to a
  recursive copy, size verification, then deleting the source.
- Retries (about 5 s, 100 ms sleeps) on access denied, sharing violation and lock violation, the errors an antivirus scan causes.
- Long paths: raw Win32 calls use the `\\?\` form.
- Every failure carries the Windows error code, its text and the exact file.
- A journal of what a step created or replaced, so a failed install rolls back (new files removed, replaced files restored). The
  install record is written last, so an interrupted update is simply run again.

## Pre-flight

Before anything is touched: target writable (probe file created and deleted), free space against what is needed, path length,
OpenYR not running from the target, sources readable. All problems are reported together in plain words.

## Install log

Every setup, update and mod install appends to `<OpenYR>\Logs\install-<date>.log` (steps, errors with codes). When the install folder
cannot be written the log goes to `%TEMP%`. Error messages name the log.

## Test matrix

Unit tests: tests/setup (file layer, pre-flight, log, journal, install) and tests/launcher (mod install, patch). Package check:
`scripts/check_install.ps1` (install to another drive, read-only target, locked file during the mod install, non-ASCII and long
paths). Manual later: Windows Sandbox with a standard user, UAC on and Defender on.

## Progress

- [x] 1. This note
- [x] 2. Shared file layer, call sites replaced
- [x] 3. Pre-flight
- [x] 4. Install log written by setup, update and mod install; "Send report" still open (see below)
- [x] 5. Portable default C:\Games\OpenYR (an AppData install is updated in place), Program Files refused, asInvoker for setup and launcher; the game and launcher write nothing to AppData (settings and saves in user\, mods in Mods\, staging in Mods\.downloads, logs in Logs\)
- [x] 6. check_install.ps1 cases (scripts\check_install.ps1 lives in the root checkout repo, not in OpenYR): other drive (real D: here), read-only target, held file with retry and with a clear failure, accented and long paths
- [ ] Later: offer to move an AppData install to the new folder (Legacy_Install_Folder() is ready for it); Windows Sandbox matrix
- [ ] Later: "Send report" for install logs (the report uploader is inside the game, code/report; the launcher would need its own POST to the report server)
- [ ] Later: staging of the setup's own files and the patch's staging folder still sit in the install folder (same volume, fine); a journal that survives a killed process (a stopped install is re-run today)
