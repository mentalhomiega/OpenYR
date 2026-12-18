# The content window

`OpenYR.exe` has a window that shows what OpenYR needs to run and lets the player fix it. It does not need the game to start. The window has three lists and a footer:

1. **Game content.** One row per package (Red Alert 2 base files, Yuri's Revenge files, Music, Campaign movies) with a short description, a Required or Optional tag, and a state: Installed, Missing, or Update available. A missing package has a Copy from source button when a source on this PC has its files. Detect installations looks again.
2. **Sources found on this PC.** The First Decade, the EA app or Origin, Steam, original discs, and folders the player chose with Browse. Each row names what the source offers and whether its files were verified. Copy missing files copies what the game lacks from that source.
3. **Mods.** One row per community mod with its version, author, state (Installed, Update available, Not installed), what it needs, and its links. The links are the website, the ModDB page and the community link, in that order, and only those the mod has. An installed mod has Play and an out-of-date one Update. A missing mod has Install, which downloads it or opens its page, and From file..., which installs a zip or folder the player already has (see [Installing a mod from a file](#installing-a-mod-from-a-file)).
4. **Footer.** Open mod folder, and Play OpenYR. Play is unavailable while a required package is missing, and the footer says which.

Each state has a text label and an icon shape: a circle with a check (installed), a triangle with an exclamation mark (missing), a circle with an up arrow (update available), a square with a plus sign (not installed). Colour is not used to tell them apart.

We never download Red Alert 2 or Yuri's Revenge files. Package files are copied from the player's own copy of the game.

## When the window opens

- When a required package is missing, before the mod picker, unless the run is `/QUIET`, `/CHECKONLY` or `/NOCONTENT`.
- With `/CONTENT`, whatever is installed.
- From the Start Menu entry "OpenYR content and mods", which runs `OpenYR.exe /CONTENT /NOGAME`. The setup writes it with the other shortcuts and the uninstaller removes it.
- From the game: the Mods tab of the settings has a "Get mods and game content..." button that starts `OpenYR.exe /CONTENT /NOGAME` beside `Game.exe` and leaves the game running. A mod installed there shows in the list after the game restarts.
- From the mod picker's Content button. The picker is built again when the window closes, so a mod installed there shows in it.

With `/CONTENT /NOGAME` the window is a way in on its own, also while the game runs: closing it ends the run and nothing starts, and Play OpenYR does not start the game.

Play OpenYR continues to the mod picker and the game. Play on a mod row sets the player's `Mods=` to that mod (the same setting the picker writes) and starts the game. Closing the window ends the run.

A launcher with no `content.ini` beside it logs that and goes on without the window.

## Where files go

| What | Where |
| --- | --- |
| Package files | The install folder, beside `OpenYRGame.exe`. The game looks there before any other folder. The player's own copy of the game, named by `DataDirectory=`, is read and never written. |
| Mods | `Mods\<folder>` in the install folder, beside `OpenYRGame.exe`. The game and the mod picker read it before the `Mods` folder of the data directory. |

A package counts as installed when its files are in the install folder or the data directory. A `-DATADIR=` argument replaces the data directory for the check.

A file is hard-linked when the source is on the same volume, and copied otherwise. A copy goes to a temporary name and is renamed when it is whole, so a cancel or a full disk leaves no half file.

## The data file

`content.ini` is UTF-8 and sits beside `OpenYR.exe`. A line that starts with `;` or `#` is a comment. A byte order mark is accepted. `/CONTENTDATA=<file>` reads another file. A section whose name starts with `Package.`, `Source.` or `Mod.` defines one entry; the rest of the name is its id. A file that does not parse is refused whole and logged. A link that is not an `https://` address is dropped and logged.

### Package

| Key | Meaning |
| --- | --- |
| `Name`, `Description` | Shown in the row. |
| `Required` | `yes` makes Play unavailable while the package is missing. |
| `Files` | Comma-separated entries that must all be found. An entry may list alternatives with `\|` (`audiomd.mix\|audio.mix`) and may hold `*` and `?`. |
| `Optional` | Patterns that are copied when a source has them and never change the state. |
| `Known` | `name,size,sha256`, repeatable. An installed file of another size makes the package Update available. A copied file that does not match is deleted. |

The required files are those `OpenYRGame.exe` mounts at startup that retail copies hold as loose files: `RA2.MIX`, `LANGUAGE.MIX`, `RA2MD.MIX` and `LANGMD.MIX`. `AUDIOMD.MIX` is not required: the Steam, EA app and First Decade copies keep it inside another archive, where the game finds it, so it is in `Optional` with `AUDIO.MIX`. `EXPANDMD01.MIX` and the other expansion, map and cache archives are optional in the game, so they are in `Optional`.

### Source

`Kind` is one of:

| Kind | Where the folder comes from |
| --- | --- |
| `registry` | `Key=` lines, each read under HKLM and HKCU in both registry views, from the value `Value=` (default `InstallPath`). |
| `steam` | `Folder=` names under `steamapps\common` in each Steam library. |
| `folder` | `Folder=` paths, with `%NAME%` expanded from the environment. A path whose variable is not set is skipped. |
| `disc` | The root of each CD or DVD drive; `Probe=` names a file that must be on it. |
| `browse` | Folders the player chose. Its `Name` is used for a folder no other source claims. |

`SubFolder=` (repeatable) names folders inside the source that may hold the files, such as `INSTALL` on a disc.

`Id=name,size,sha256` (repeatable) lists files that identify the source by content. A source whose files all match is Verified. A source with no `Id=` lines is found by file names and shown as not verified. A source that has an identifying file with another size or digest is shown as not recognised and offers nothing. A folder the player browses to is named after the first source it matches by `Id=`.

`OpenYR.exe /IDENTIFY=<folder>` prints the `Id=` lines for the package files in a folder, so we can add the files of a retail copy without typing digests.

### Mod

| Key | Meaning |
| --- | --- |
| `Name`, `Author`, `Version`, `Description` | Shown in the row. `Version` is compared, number by number, with `Version=` under `[Mod]` in the installed `mod.ini`; an older one is Update available, and a mod folder with no version counts as installed. |
| `Folder` | The folder under `Mods`. A single folder name. |
| `Needs` | Comma-separated mod ids. A mod whose needs are not installed has Play unavailable and the row says what is missing. |
| `Website`, `ModDB`, `Community` | `https://` links, shown in this order. Install opens the ModDB page when the mod has no download; with no ModDB page it opens the first link. |
| `DownloadUrl`, `DownloadSize`, `DownloadSha256` | The download. All three are required together. The URL is `https://` or an absolute local path (used by the tests). |
| `UnpackedLimit` | The most the zip may unpack to, in bytes. The default is 16 GB. |

A mod unpacked into `Mods` by hand is detected as installed without any of this. The window also detects a mod in the `Mods` folder of a separate data directory, and reads its version there. A mod in both places is detected from the install folder. Update and Install always write to the install folder, which then takes precedence over the older copy; the older copy is not touched.

## Installing a mod from a download

1. The zip goes to `<data directory>\openyr-download.tmp\<id>\package.part`. A partial file from an earlier try is continued with a range request; a server that cannot send a range restarts the file. Each try that fails is repeated up to three times.
2. The size and SHA-256 must match the data file. A mismatch deletes the download and fails.
3. The zip is unpacked beside `Mods`. An entry that would leave the folder (`..`, a drive or a rooted path) or a total over the limit fails the whole unpack. A zip with one top folder is taken from inside it.
4. The folder is swapped in as `Mods\<Folder>`. An installed folder is moved aside first and put back on any failure.
5. On success the download folder is removed. After a failure or a cancel, only the partial or verified download stays, for the next try; the installed mod is untouched. The row shows the stage and percentage, and its button becomes Cancel. The install runs on a worker thread (`WorkerType` in `launcher_content.h`) while the window keeps handling messages, so a long download, check or unpack never freezes the window, and the Cancel button and the close button reach the job at once. Copying game files still runs on the window thread, and reports its progress from there.

The download keeps the launcher's rules: `https://` only, TLS 1.2 or later, no redirect to `http://`, and a stop at the size the data file gives.

## Installing a mod from a file

A mod with no `DownloadUrl` offers From file... in its row. With no link either, the row has only Install from file..., and its note says there is no download link yet. The button offers a zip file or an unpacked folder.

1. A zip goes through the same unpack as a download, with the same checks: an entry that would leave the folder or a total over `UnpackedLimit` fails the whole install. A folder is copied under the same size limit; links in it are skipped.
2. The mod root is the top of the zip or folder when it holds `mod.ini`, otherwise its single top folder when that holds `mod.ini`. If neither holds one, the mod's own files decide: when the data file gives the mod `Marker=` files (any one) and a manifest, the folder within three levels that holds a marker file becomes the root, and OpenYR writes its `mod.ini` there from the manifest (`Ini.<Section>.<Key>=<value>` lines of the mod's entry in `content.ini`, the only copy of the template). The official Mental Omega and Gedo downloads have no `mod.ini`, so they install this way. With no `mod.ini` and no marker file the install is refused, naming the expected files, and nothing changes.
3. Only the mod's own files are kept. A player's own Mental Omega folder also holds a mission pack, client files, saves and more, and none of that belongs in `Mods\<Folder>`. The `[Files.<Id>]` section of the mod's entry in `content.ini` lists the files of the mod (one `File=` line each: a path below the mod folder, with `*` and `?`, case ignored). A folder is filtered while it is copied, and the chosen root is filtered once more by its exact paths; a zip is filtered after unpacking. `mod.ini` always stays. The install log names every skipped file and counts them. `Require=` lines of the mod's entry name files that must be among the kept ones; if one is missing the install is refused, naming it, and the installed mod stays. A mod with no `[Files.<Id>]` section is installed as a whole. Mental Omega's list covers both layouts of the official download: the loose mod folder and the CnCNet client folder players have, where the mod's files sit among the game's, the client's and other packs'. From the client folder it takes `INI\*` (the lobby's modes, options and map code), the files of `Resources\` by name (the client art and ini files a mod menu theme can read, not its programs or renderer files), `MapsMO\*.map`, `expandmo*.mix`, `mapsmo03.mix`, `movmo03.mix`, `multimo.mix`, `thememo.mix` and `RA2MO.ini`. The game opens a map by its name in the mod folder, not in `MapsMO\<kind>\`, so the `Flatten=MapsMO\*.map` line of the mod's entry moves those maps up to the top of the mod folder as it installs. It leaves out `Client\`, other mission packs, the game's own files (`ra2*.mix`, `expandmd*.mix`, `movies*.mix`, `maps*.mix`, `language*.mix`), saves, screenshots and programs. The lists for Mental Omega 3.3.6 and the Gedo Edition are generated from the official files by `scripts/gen_mod_files.py` (names only; its header gives the Mental Omega command line), so a new official version is one run of the script. The same filter applies to every way of installing a mod from a path; the file work is `setup::Keep_Matching_Files` in the shared file layer.
4. The mod root is swapped in as `Mods\<Folder>` as for a download: an installed folder is moved aside and put back on any failure.

A player can also put the folder in `Mods\<Folder>` by hand; the window then shows the mod as installed. Open mod folder opens `Mods`.

## Installing from the Mods page

The game installs mods itself: the Mods page (`code/ui/screens/mods`) lists the mods of `content.ini` that are not installed and offers Install from zip..., Install from folder..., and the mod's download or page. `code/modinstall.h` runs the calls described above (`Install_Mod`, `Install_Mod_From_Path`) from the library `OpenYRLauncherContent`, which the game links, on a worker thread that goes on when the page closes. One install runs at a time.

The player picks a file, not a mod, so `Identify_Mod` works out which mod it holds. A mod of the data file is known by its `Marker=` files; a file that holds the markers of two, such as a client folder with Mental Omega and Gedo, counts as the one selected in the list. Any other mod needs a `mod.ini` at the top or in the single top folder, and installs whole, under the name of that folder, the chosen folder or the zip. An install over a mod that is in force is refused, because the game has its archives open; an install over any other mod asks first.

`ui modsource <path>` in a menu script gives the next Install button its path, so `tests/autotest/settings-mods-install.txt` runs an install without the file dialog. It installs `tests/autotest/mods-install`.

## ModDB

The shipped entries for Mental Omega and Mental Omega Gedo Edition have no `DownloadUrl`. Their Install button opens the ModDB page in the default browser, and From file... installs what the player downloads there. We add a download only after ModDB's terms allow an automated download and the mod's team agrees.

## Switches

| Switch | Effect |
| --- | --- |
| `/CONTENT` | Opens the window even when nothing is missing. |
| `/NOCONTENT` | Does not open the window this run. |
| `/CONTENTSTATE` | Writes every package, source and mod with its state to the log and standard output. No window; the launcher exits. |
| `/CONTENTDATA=<file>` | The data file for this run. |
| `/CONTENT /NOGAME` | Opens the window and starts nothing, also while the game runs. The Start Menu entry and the game's Mods tab use it. |
| `/INSTALLMODFILE=<id>,<zip or folder>` | For the tests: installs that mod from the file as soon as the window is drawn, without the file dialog, and closes the window unless `/CONTENTSHOT=` is given. |
| `/IDENTIFY=<folder>` | Writes the `Id=` lines for the package files in the folder. |
| `/CONTENTSHOT=<file.bmp>` | For the tests: saves a picture of the window once it is drawn, then closes it. |
| `/CONTENTTALL` | For the tests: opens the window tall enough to show every section. The default height fits a 1080p screen and the list scrolls. |

## Tests

- `LauncherContentTests` (ctest `launchercontent`) covers the data file, the state of packages and mods, source identification with fake folders (verified, not verified, a mismatch, a browsed folder), copying (copy, link, keep, replace, cancel, a known digest), unpacking (folders, an entry that leaves the folder, a limit), the mod install against local files (success, update, bad checksum, wrong size, a bad zip, cancel and resume), the install from a zip or folder (top folder, files at the root, an entry that leaves the folder, no `mod.ini`, the limit), the worker thread that runs the mod install (its own thread, the newest progress line, cancel, and the wait on drop), and the actions of a mod row, including a mod with no download and no link.
- `launcher_content_e2e.ps1` (ctest `launcher_content_e2e`) runs `OpenYR.exe` against fake folders: the state report, `/IDENTIFY`, the window drawn to a picture, the runs that must not show it, and a missing data file.

The buttons, the folder dialog, the links and the picture's contents are checked by hand.

## When an install fails

The setup, the update patch and the mod install share one file layer (`tools/setup/setup_files.*`, design in [INSTALLER_REWORK.md](INSTALLER_REWORK.md)):

- Before anything is written a pre-flight check tests that the folder can be written (a probe file), that the drive has room, that the path is short enough for the game (259 characters), that the sources can be read and that OpenYR is not running from the folder. Every problem is reported at once, in words, and nothing is changed.
- A move or a delete retries for about five seconds when an antivirus scan or another program holds the file. A folder that cannot be renamed (held files, another drive) is copied, checked and the old one removed.
- Files are staged inside the install folder (`Mods\.downloads` for mods), on the same drive as their destination.
- A failed setup puts back the files it replaced and removes the ones it added. The install record is written last, so a stopped install is simply run again.
- Every run appends to `Logs\install-<date>.log` in the install folder (or `%TEMP%\OpenYR-install-<date>.log` when the folder cannot be written). Error messages name the log.
