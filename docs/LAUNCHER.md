# The OpenYR launcher and beta updates

`OpenYR.exe` is the launcher the setup program (`OpenYR-beta<N>-Setup.exe`) installs beside `OpenYRGame.exe`. The setup is the supported way to install and update; the zip is a fallback and has no install record, so the game offers no updates for it. The Start Menu and desktop shortcuts start it. It starts `OpenYRGame.exe` with the same arguments. Before that it lets the player pick a mod. It never starts a second game while one from the install is running.

The game checks our GitHub releases for a newer beta and offers it on its title menus. We never update without the player pressing Update, and the check never delays the menus.

## When something goes wrong

- Every run of the launcher appends to `user\OpenYR-Launcher.log` in the install folder ([Logs](#logs)). Send that file with a report about an update or the mod picker.
- The game's own update lines (`UPDATE feed failed`, `UPDATE offered`, `UPDATE not offered`) are in the newest file of the `Debug` folder.
- To stop update checks, set `Check=no` under `[Update]` in `OPENTS.INI`. The game and the launcher still start.
- A failed update leaves the installed version as it was and starts it. Run the newest `OpenYR-beta<N>-Setup.exe` over the install to update by hand; settings and saves are kept.
- To stop the mod picker from opening, tick "Do not ask again" in it, or turn off "Ask which mod to use when OpenYR starts" on the in-game Mods page. The launcher's `/PICKER` switch shows it again for one run.

## The game executable's name

The game is `OpenYRGame.exe`. Builds before the rename shipped it as `Game.exe`, a name that NVIDIA's overlay and GeForce Experience match to another game. The debug build is `OpenYRGameD.exe`, and the symbol and map files follow the new name.

An install that still has `Game.exe` keeps working:

- The launcher starts `OpenYRGame.exe`, and starts `Game.exe` only when `OpenYRGame.exe` is missing. It counts a running game of either name as running.
- The setup writes `OpenYRGame.exe` and then removes `Game.exe`, which the install record names. A `Game.exe` the record does not name is not ours, and stays. Shortcuts that the setup made earlier, to the launcher or to `Game.exe`, are made again to start the launcher.
- A file-level update writes `OpenYRGame.exe` first and removes `Game.exe` last. A `Game.exe` that cannot be removed stays, and the update still counts. The record no longer names it.
- A launcher from before the rename refuses a file list without `Game.exe`, so it falls back to the setup, which does the same work.
- Shortcuts that the player made to `Game.exe` itself are not changed. They stop working once `Game.exe` is removed and have to be pointed at `OpenYR.exe` or `OpenYRGame.exe`.
- Settings, saves and the user folder do not depend on the executable's name.

## What the game does

1. On its first title menu, the game reads the installed beta from `openyr-install.ini`, the record the setup writes. Without that record, for example in an unpacked zip, it checks nothing and shows no panel. It also checks nothing when `[Update] Check=` is off or OPENTS.INI names no Yuri's Revenge folder.
2. A worker thread fetches the release feed, and the menus stay responsive. A feed that cannot be reached, or does not parse, is logged in the game's debug log as `UPDATE feed failed: <reason>` and no panel appears.
3. The launcher's own code decides the offer: a newer beta with both release assets. A pre-release is offered like a full release and marked experimental (see "Experimental builds"); a draft is never offered. When the feed lists several qualifying releases, the newest beta is offered. The game logs `UPDATE offered: ...` or `UPDATE not offered: ...`, and the offered line ends with `(experimental)` for a pre-release.
4. An offer shows a panel at the top right of the title menus, under the profile panel in the modern style and in the top right corner in the classic style. It reads "Beta 34 is available" over "You have Beta 33, 3.1 MB download", with the buttons Update and Later. The size is the patch's when the offer includes one (see "File-level updates") and the setup's otherwise, and is left out when the feed gives no size. The panel never shows in a match.
5. Later hides the panel until the game is started again.
6. Update starts `OpenYR.exe` from the install folder with `/UPDATENOW=<game process id>` and closes the game. If the launcher cannot be started, the panel says why and the game keeps running.

## What the launcher does with /UPDATENOW

1. It waits for the game's process to close, up to 60 seconds.
2. It reads the feed again, as the check above does, and stops with a message if nothing newer is offered. It does not ask a question.
3. It copies itself to a temporary folder and starts the copy. When the offer includes a patch, the copy tries the file-level update below first. Otherwise, or when that fails, it downloads the setup and its checksum, checks the SHA-256 digest, waits for the launcher to close, runs the setup silently over the install, and then starts `OpenYRGame.exe`.
4. A failed download, a checksum that does not match, or a setup that does not finish stops the update. The copy tells the player and starts the version already installed.

Both routes run only after the game has closed: the launcher waits for the game's process (step 1), the copy checks that no `OpenYRGame.exe` from the install is running, and the install is changed only once the launcher has closed too.

The copy runs from the temporary folder because the setup replaces `OpenYR.exe` in the install. The launcher exits as soon as the copy starts, so nothing in the install folder is in use while the setup runs.

## File-level updates

A hotfix changes a few files, so the release also offers a list of every installed file and a patch with only the files that differ from one earlier build. The update copy then downloads a few megabytes instead of the whole setup.

1. The offer includes a patch when the release has `OpenYR-<tag>-files.json` and `OpenYR-<tag>-patch-from-<installed build>.zip` for the build the install record names, and the patch is at most `[Update] PatchMaxPercent=` percent of the setup's size. A feed that gives no sizes does not limit it. A release with no patch for the installed build, for example when the player skipped several betas, offers the setup.
2. The copy reads the install record and the file list, then hashes every listed file on disk. A file that is missing or differs from the list is changed, whatever the record says, so a damaged install is repaired by the same update. Files that the record names and the list does not are removed, except the uninstaller.
3. If any file needs writing, the copy downloads the patch zip. Each file in it must have the size and SHA-256 that the list gives, and every file to write must be in it. Otherwise nothing is changed.
4. The files are staged in `openyr-update.tmp` inside the install. The copy then waits for the launcher to close and moves each old file into the stage, moves the new file in, and replaces `openyr-install.ini` with the new build, commit and file list. It hashes the written files again. Any failure puts every old file back and removes the stage.
5. On success the stage is removed, the Apps & Features version is updated, and the game starts. On any failure the install is as it was, the copy logs `No patch: <reason>`, and the update goes on with the setup (steps 3 and 4 above).

The patch never reads or writes `user\`, `OPENTS.INI`, `Debug\` or the install record's other lines: the list may not name them, and the loader refuses such a list. The uninstaller is written only by the setup, so a patch keeps the one that is installed. The record's file list stays exact, so an uninstall still removes every file.

A patch is one zip, so an update is one download, and a release carries one zip for each build we patch from. A zip is deflated; the setup's own package stays stored.

## Experimental builds

We publish each tester build as a GitHub pre-release first and clear the flag once the full test run has passed. The default feed, `releases?per_page=10`, lists the ten newest releases, so the check sees pre-releases too.

- An offered pre-release is labelled in the panel: the title reads "Beta 35 (experimental) is available", and a line below says that the build passed our basic checks, the full test run is still going, and the player can stay on the current build. The launcher's question (`AskInLauncher=yes`) carries the same two words and line. Update and Later work as for a full release.
- `[Update] OfferExperimental=no` stops pre-releases from being offered. The newest full release is still offered.
- A draft is never offered.
- The version text at the bottom left of the title menu names the build the game folder is: the `Build=` line of `openyr-install.ini` (the same build the update check compares with the feed), then the `Build=` line of an `OPENYR-BUILD.txt` beside `OpenYRGame.exe` (a zip extracted into a folder), then the name given to CMake as `OPENTS_BUILD_NAME` when the build was made. With none of these it reads `Dev build after Beta 35.2`, naming the newest beta tag the source contains, or the nightly label for a nightly build. A source tree with no beta tag reads `Dev build`. The commit and `x64` in brackets always come from the running `OpenYRGame.exe`, so they follow the binary even when the install record is older.
- When the feed lists the running build as a pre-release, the modern title menus show "Experimental build" under the version at the bottom left. The note goes away at the next check after we clear the flag. The classic menus show no version, so they show no note.
- A feed that is one release object, such as the latest-release address, works too.

## Asking in the launcher

With `[Update] AskInLauncher=yes`, the launcher checks the feed before it starts the game, and asks "Beta 23 is available (you have Beta 22, 3.1 MB download). Update now?" with the buttons Yes and Not now. Not now, or closing the question, starts the installed version. A Yes continues as in step 3 above. The game still shows its own panel.

## The mod picker

The picker is a window that lists "Yuri's Revenge (no mods)" and every folder in the `Mods` folder of the install folder and of the data directory, by the mod's name from its `mod.ini` or, without one, the folder's name. Selecting a row shows the mod's description. Play saves the choice and goes on; Cancel, the close button and Escape end the run.

The picker opens on the mods now in force, which are the `Mods=` list under `[Options]` in the player's settings or, when the settings have none, `[Paths] Mods=` in `OPENTS.INI`. A list that is not exactly no mods or one mod from the `Mods` folder, such as several mods, a folder that does not exist or a mod outside the `Mods` folders, adds a first row, "Keep the current mods", which is selected. Playing with that row leaves the list as it is. Picking any other row replaces the whole list with that one choice, so the picker never reorders or drops mods unless the player picks another row.

When `content.ini` is beside the launcher, the picker has a Game files... button that opens the game files window ([INSTALLER.md](INSTALLER.md)) and returns to the picker when it closes. The picker is drawn in the style of the game's menus with the shared paint helper, scaled to the monitor's dpi, and works from the keyboard: Up and Down choose a row, Tab moves between the controls, Enter plays and Escape cancels.

The picker is not shown, and the log says why, when:

- `/QUIET`, `/CHECKONLY` or `/NOPICKER` is given.
- The arguments for the game contain `-MOD=`, `-DATADIR=` or `-USERDIR=`, which decide the mods or the folders the picker would read.
- The player ticked "Do not ask again". `/PICKER` shows it anyway.
- There is no mod folder and the list in force is empty, so there is nothing to pick.

### Where the choice is stored

The launcher writes the choice as `Mods=` under `[Options]` in the settings file the game writes: `RA2MD.INI` (or the file `[Files] Settings=` names) in the user directory. It changes that line alone and keeps every other line and its line ends. When the user directory has no copy, the new file starts from the copy the game would read, in the install folder or the data directory. Choosing no mods writes `Mods=,`, which overrides a list in `OPENTS.INI`, as the in-game Mods page does.

The in-game Mods page and the picker read and write the same key with the same rules, so each shows what the other chose. A mod chosen in the launcher is in force the next time `OpenYRGame.exe` starts, and a list saved in the game is the picker's starting point. The launcher compiles `code/modchoice.cpp`, the code behind the in-game page, for the list syntax and the rules for which folder names a list can hold. A folder whose name holds a comma or semicolon, or starts or ends with a space, is not offered.

"Do not ask again" writes `ModPicker=no` under `[Launcher]` in the same file. The launcher and the game read the value as a boolean: a value starting with `N`, `F` or `0` is no, and anything else, or no key, is yes. The in-game Mods page has a check box, "Ask which mod to use when OpenYR starts", for the same setting.

## Settings in OPENTS.INI

| Key | Default | Effect |
| --- | --- | --- |
| `[Update] FeedURL=` | the ten newest GitHub releases | The release feed. An `https://` address, or an absolute local path for tests. A plain `http://` address is refused. |
| `[Update] Check=` | `yes` | `no`, `0`, `off` or `false` turns update checks off, in the game and in the launcher. The game still starts. |
| `[Update] AskInLauncher=` | `no` | `yes`, `1`, `on` or `true` makes the launcher check the feed and ask before it starts the game. |
| `[Update] OfferExperimental=` | `yes` | `no`, `0`, `off` or `false` stops pre-releases from being offered. |
| `[Update] PatchMaxPercent=` | `80` | A patch is used only when its size is at most this percent of the setup's. `0` turns patches off, and the update always downloads the setup. A value that is not a number from 0 to 100 reads as 80. |
| `[Paths] DataDirectory=` | set by the setup | The Yuri's Revenge folder. The update passes it to the setup. |
| `[Paths] UserDirectory=` | `user` | The folder for settings, saves and the launcher log. A relative path is taken from the install folder. The mod picker writes its choice to the settings file in this folder, and beside `OpenYRGame.exe` when the key is absent, as the game does. |
| `[Paths] Mods=` | empty | The mods used while the player's settings hold no list. The picker reads it and never writes it. |
| `[Files] Settings=` | `RA2MD.INI` | The name of the player's settings file. |

The launcher reads comments as the game does: a `;` ends the value, so `Check=no ; skip` reads as `no`. When a key appears twice, the launcher takes the first. The setup keeps every other line of `OPENTS.INI` when it installs or updates, so these keys survive an update.

## Switches

The launcher passes any argument it does not know to `OpenYRGame.exe`, and so does anything after `--`. These switches are the launcher's own:

| Switch | Effect |
| --- | --- |
| `/FEED=<url or path>` | The feed for this run, instead of `[Update] FeedURL=`. |
| `/LOG=<file>` | The log file. The default is `user\OpenYR-Launcher.log`. |
| `/CHECKONLY` | Reports what it would do, as if `AskInLauncher=yes`, and exits. It asks nothing, downloads nothing, changes nothing and starts nothing. |
| `/NOGAME` | Does not start `OpenYRGame.exe`. |
| `/QUIET` | Shows no message box and asks no question. The log keeps the text. |
| `/NOSHORTCUTS` | Passed to the setup on an update. The setup writes no shortcuts or registry entry. |
| `/NOPICKER` | Does not show the mod picker this run. |
| `/PICKER` | Shows the mod picker even when "Do not ask again" is ticked. |
| `/SETMOD=<list>` | Sets the player's `Mods=` list without asking (`""` for no mods) and goes on. |
| `/CONTENT`, `/NOCONTENT`, `/CONTENTSTATE`, `/CONTENTDATA=<file>`, `/IDENTIFY=<folder>` | The game files window for the game's packages and the places that have them; see [INSTALLER.md](INSTALLER.md). |
| `/INSTALLMODFILE=<id>,<zip or folder>` | For the scripts that check installs: installs a mod from a file with no window and ends the run. `/CONTENT /NOGAME` opens the game files window alone; see [INSTALLER.md](INSTALLER.md). |
| `/UPDATENOW=<pid>` | The game with that process id asked for the update. The launcher waits for it to close, then updates without a question. The game passes it; do not pass it by hand. |

`/QUIET`, `/NOGAME`, `/NOSHORTCUTS` and `/SETMOD=` are for the tests; `/NOGAME` alone shows the picker, which makes it the way to look at the picker without starting the game. `/CHECKONLY` is for checking a feed.

The update copy also takes switches the launcher writes itself: `/UPDATE=`, `/SETUPURL=`, `/SUMURL=`, `/PATCHURL=`, `/FILESURL=`, `/FOLDER=`, `/YR=` and `/WAITFOR=`. Do not pass them by hand.

## Release assets

A release is named by its beta, for example `beta23`. A hotfix to a beta adds a dot and a number of 1 or more, for example `beta34.1`; its assets are `OpenYR-beta34.1-Setup.exe` and so on. The first two assets are required; the packager (`scripts/package_modern.ps1`) writes all of them:

| Asset | Contents |
| --- | --- |
| `OpenYR-beta23-Setup.exe` | The setup with its package, as the packager writes it. |
| `OpenYR-beta23-Setup.exe.sha256` | The SHA-256 digest of the setup as 64 hex digits. A file name after the digest, as `sha256sum` writes, is allowed. The file is refused if a later line holds text or any control character other than tab and line ends. |
| `OpenYR-beta23-files.json` | Optional. `format` 1, `build`, `commit` and `files`, each file with its `path` (forward slashes, relative to the install), `size` and `sha256`. It lists the package files the setup installs and no others: not `user/`, the Play scripts or the README. |
| `OpenYR-beta23-patch-from-beta22.zip` | Optional, one per build we patch from, and used only with the file list. A deflated zip of the files that are new or differ from beta22. |

`-PatchFrom` on the packager names the builds to patch from, as a `files.json`, a package folder, or a version whose `OpenYR-<version>-files.json` is in `build\packages`. It prints the files each patch removes; the launcher works the removals out from the install record and the list, so the zip holds none. We pass the last one or two releases. The packager keeps every `files.json`, which is what later builds patch from.

The default feed lists the ten newest releases. A tag that is not a beta name is never offered. Beta numbers compare as numbers, so `beta9` is older than `beta22`. Within a beta the hotfix number decides: `beta34` is older than `beta34.1`, which is older than `beta35`. `beta34.0`, `beta34.` and `beta34.1.2` are not beta names. The label shows `Beta 34` or `Beta 34.1`.

The checksum comes from the same release as the setup. It catches a damaged or cut-short download. It does not protect against a release that was changed on GitHub; we do not sign releases yet.

## What the update checks

- A feed read over `https://` may name only `https://` assets. A local feed, which the tests use, may name local files.
- A download stops with an error at 512 MB, or when it passes the length the server declared. The launcher offers TLS 1.2 and 1.3 and refuses a redirect from `https://` to `http://`.
- A download follows redirects one hop at a time (GitHub sends release files to `release-assets.githubusercontent.com`), so an error names the host that failed, not `github.com`. It uses the system proxy settings, and alternates with the machine's WinHTTP settings between tries. The limits are per step: 15 s to connect, 60 s of silence while reading, and 3 hours in all. A try that fails for a reason that can pass (a timeout, a dropped or reset connection, a name that did not resolve, a body cut short, a 408, 429 or 5xx answer) is repeated up to four times, after 2 s, 6 s and 15 s, and continues the part already on disk with a range request when the server allows it. A 403, a 404, a bad certificate or a refused redirect is not repeated. The feed gets two quick tries.
- The message says what failed, for example "release-assets.githubusercontent.com is having trouble (status 503) for OpenYR-beta36.2-Setup.exe. Tried 4 times." The install log has one `Network:` line for each try, redirect and failure, with the host, the step and the WinHTTP error code.
- A player more than two builds back has no patch for the release (we publish patches from the two previous builds only), so the update downloads the full setup. That is a normal path, not an error. A patch that fails to download or apply also falls back to the full setup.
- The update copy runs from `%TEMP%\OpenYR-Update-<process id>-<random digits>`. Only the current user and SYSTEM can open that folder, and the launcher stops the update if it cannot make the folder that way.
- When the update ends, the copy removes its own folder only if the folder is an `OpenYR-Update-*` folder directly in `%TEMP%`, and its path has no `%` or quote. A copy started by hand elsewhere leaves its folder alone.
- The launcher and the setup load DLLs from System32 only.
- The setup is not signed, and Windows does not check a signature before the launcher runs it.

## Logs

Each run appends to `user\OpenYR-Launcher.log`: the feed it read, the decision, what it started, and the setup's own lines from an update. The setup's `/LOG=` writes to the same file.

## Tests

- `LauncherTests` (ctest `launcher`) covers the beta names, the JSON feed, the asset choice, the checksum file, the update decision, the INI keys, the process id and the update-now command, and argument quoting.
- `LauncherModsTests` (ctest `launchermods`) covers the INI text the launcher reads and edits, the settings and mod folders it finds, the choices the picker offers and their agreement with the game's `ModChoiceClass`.
- `LauncherPatchTests` (ctest `launcherpatch`) covers the file list, the plan against files on disk (changed, missing, damaged, removed), reading stored and deflated patch zips, applying a patch, a file whose digest does not match (nothing changes), a patch with a missing or wrong-sized file, a rollback when a file cannot be replaced, and the install record after a patch. `LauncherTests` also covers choosing the patch for the installed build, the size limit, and the https rules for the new assets.
- `launcher_e2e.ps1` (ctest `launcher_e2e`) installs a fake beta22, reads a local feed, runs a check-only pass, runs the update asked for in the game (`/UPDATENOW`) against a feed with nothing newer and against beta23, runs the update copy against a bad checksum, a setup that refuses the Yuri's Revenge folder, and a good download, then checks the install and `/SETMOD`. It then updates beta23 to a beta24 by patch, using the packager's own file list code, and to a beta25 whose patch has a file that fails the list, which falls back to the setup. It starts no game and shows no dialog. It writes only under a temporary folder.

- `launcher_net_e2e.ps1` (ctest `launcher_net_e2e`) runs the real download and feed code and the update copy against a local Python server (`launcher_net_server.py`, loopback `http://` accepted only with `OPENYR_TEST_LOOPBACK_HTTP=1`) that cuts a download, stalls past the idle timeout, ignores `Range`, redirects to another host name, resets connections, answers 503, 403 and 404, and always ends short. It checks the retry counts, the range requests, the error wording and the `Network:` lines in the log. It skips (exit 77) without Python 3 and takes about three minutes. `LauncherTests` covers the error mapping, which failures are retried, the resume decision and the redirect rules.

- `tests/autotest/update-panel-menu.txt` gives the title menu inline release text through the `ui updatecheck <build> <feed>` step, and checks the log lines for an offer, no offer and a missing feed, with a screenshot of the panel and the Later button. It does not press Update.

- `LauncherContentTests` (ctest `launchercontent`) and `launcher_content_e2e.ps1` (ctest `launcher_content_e2e`) cover the game files window's logic and switches; see [INSTALLER.md](INSTALLER.md).

The picker window, the question dialog, a running game, the Update button and the progress window are not covered by these tests. Check them by hand when the launcher or the panel changes.

## Open questions

### The update has no signature

The launcher checks the setup's SHA-256, but the digest comes from the same release as the files, and an asset URL only has to start with `https://`. The check catches a bad download. It does not catch a changed release: whoever can edit the release (or the account that publishes it) can replace the setup, its digest and the file list together. The setup is not code-signed either, so a new tester meets the SmartScreen warning, which `TESTERS.md` does not mention.

Proposal, not built yet, because it needs a key and a signing step that the lead decides on:

1. Sign `OpenYR-<build>-files.json` and the setup's `.sha256` text with an Ed25519 key. The public key (32 bytes) is compiled into `OpenYR.exe` and the setup; the private key stays on the packaging PC, off the repository and off GitHub. The packager writes `<file>.sig` beside each signed file and the release carries them.
2. The launcher refuses a file list or digest whose signature does not verify against the built-in key, logs why, and treats it as no update (the same path as a missing feed). A single-file Ed25519 verifier (about 400 lines, public domain, no new dependency) does the check. The files.json hashes already cover every installed file, so signing the list covers the whole install.
3. Pin the download hosts to `github.com` and `objects.githubusercontent.com` for the setup, patch zips and feed, instead of any `https://` address.
4. Key loss or leak: the next release carries a second public key signed by the first, and the launcher accepts a new key only through that chain. We keep an offline copy of the private key. The decision for the lead is who holds it.
5. Add one line to the install section of `TESTERS.md` on the SmartScreen prompt ("More info", then "Run anyway") until the setup is code-signed. A code-signing certificate costs money each year and is a separate decision.

Effort: about one day for steps 1 to 3 with a unit test (good signature, bad signature, missing signature, wrong host).
