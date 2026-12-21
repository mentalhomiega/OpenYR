# Installer, updater and mod install rework

This page records why we reworked the installer, updater and mod install, how they work now and what is still
to test. The rework shipped from Beta 36.2.

## What failed in Beta 36 and 36.1

Testers hit errors that stopped an install or a mod install:

- The install went to `%LOCALAPPDATA%\Programs\OpenYR`, a folder under AppData that antivirus and sync tools watch closely, and that is
  often on a different drive from the game and from the temp folder.
- Antivirus holds freshly unpacked files open. A plain `MoveFileExW` of the unpacked mod folder then fails with access denied or a
  sharing violation ("Could not put Mental Omega in ...\Mods"). Earlier builds failed with "no mod.ini" when the unpack was half done.
- Moves across drives fail, since a folder cannot be renamed to another volume.
- Each place that moves files (setup, update patch, mod install, content download) had its own call and its own error text, usually
  without the Windows error code and never with the file that blocked it.
- Nothing was logged, so a report from a tester said nothing about where it stopped.

## The folder layout

Everything lives in one OpenYR folder, default `C:\Games\OpenYR` (or `<drive>:\Games\OpenYR` on the chosen drive). Never Program Files,
no administrator rights, no UAC prompt (the setup manifest is `asInvoker`).

    <OpenYR>\OpenYRGame.exe, the launcher, the game files
    <OpenYR>\user\        settings and saves
    <OpenYR>\Mods\        mods
    <OpenYR>\Logs\        install logs
    <OpenYR>\Debug\       game logs

Downloads and unpacking are staged inside the OpenYR folder, on the same volume as their destination.

Only the optional Start Menu and desktop shortcuts and the Apps & Features entry live elsewhere. The player's Yuri's Revenge
folder (Steam, EA, First Decade) is read-only for us: we copy what we need and never write into it. Existing installs in
`%LOCALAPPDATA%\Programs\OpenYR` keep working, and the launcher offers to move them to the new folder (step 7).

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
- [x] 4. Install log written by setup, update and mod install
- [x] 5. Portable default C:\Games\OpenYR (an AppData install is updated in place), Program Files refused, asInvoker for setup and launcher; the game and launcher write nothing to AppData (settings and saves in user\, mods in Mods\, staging in Mods\openyr-download.tmp, install logs in Logs\)
- [x] 6. check_install.ps1 cases (scripts\check_install.ps1 lives in the root checkout repo, not in OpenYR): other drive (real D: here), read-only target, held file with retry and with a clear failure, accented and long paths
- [x] 7. Move from AppData: the launcher offers it once per build when the install is `%LOCALAPPDATA%\Programs\OpenYR` (Yes, or Not now, which is asked again after the next update; the answer is `Logs\move-declined.txt`). `Move_Install` copies and checks the whole folder, rewrites OPENTS.INI paths, repoints the shortcuts and the Apps & Features entry, and removes the new folder again on any failure. The old folder is removed by the new launcher (`/REMOVEOLD=`) after the old one exits. `/MOVEINSTALL=<folder>` moves without asking. Never quiet, never forced.
- [x] 8. Send report: `/SENDLOG`, and offered after a failed mod install or update. Packs the newest three `Logs\install-*.log` in the game's report format (`code/report/reportupload`, kind `install`), shows the file list and the end of the log first, and POSTs to the game's report server only on the Send report click. The receiver (`scripts/report_server`) accepts kind `install` now: the live server has to be updated from that folder before reports are taken (until then it answers 400 and the launcher says so).
- [x] 9. Killed-process journal: the setup writes `Logs\install-journal.txt` step by step (flushed); the next setup run or launcher start undoes it. The patch's stage folder has a `done.txt` marker; a stage without it is undone from `old\` on the next start, one with it is only removed.
- [x] 10. Windows Sandbox: not enabled on this PC (no WindowsSandbox.exe), and it was not enabled for this. Defender real-time protection is on here, and the held-file cases in check_install cover its effect. This session runs as a non-elevated user, but one that is an administrator account; a standard-user run is not available.
- [ ] Manual, later: Windows Sandbox (or a VM) with a standard user, UAC on and Defender on: run the Setup, update through the launcher, install Mental Omega from file and by download, and send an install report. A .wsb that maps the package folder read-only is enough.
- [x] 11. The setup and the game files window are drawn in the game's menu style with one paint helper (`tools/common/ui_paint.*`), scaled to the monitor's dpi, usable from the keyboard, with every state given by text or shape as well as colour. The setup installs OpenYR only; mods are installed from Options > Mods in the game, so the window has no Mods section. The Start Menu entry is `OpenYR game files`; an update removes the old `OpenYR content and mods` entry. Pictures of the setup (`/SHOTDIR`) and of the window (`/CONTENTSHOT`) are made without showing a window, and `setup_shot_e2e.ps1` checks that the picture runs stay hidden, write no shortcuts and open no message box.
