# The game files window and the setup

OpenYR is installed by `OpenYR-beta<N>-Setup.exe` (built as `OpenYR-Setup.exe`), which installs OpenYR only. It does not install mods: the player adds those from Options > Mods in the game, which reads and writes the same `Mods` folder. The setup's last page says so.

`OpenYR.exe` has a window, "OpenYR game files", that shows which game files OpenYR needs and lets the player fix them. It does not need the game to start. The window has two lists and a footer:

1. Game files. One row per package (Red Alert 2 base files, Yuri's Revenge files, Music, Campaign movies) with a short description, a Required or Optional tag, and a state: Installed, Missing, or Update available. A missing package has a Copy from source button when a source on this PC has its files. Detect installations looks again.
2. Sources found on this PC. The First Decade, the EA app or Origin, Steam, original discs, and folders the player chose with Browse. Each row names what the source offers and whether its files were verified. Copy missing files copies what the game lacks from that source.
3. Footer. Play OpenYR, and a line that says which required package is missing. Play is unavailable while a required package is missing.

Each state has a text label and an icon shape: a circle with a check (installed), a triangle with an exclamation mark (missing), a circle with an up arrow (update available), an open folder outline (a place to look for files). Colour is not used to tell them apart. The window is drawn in the style of the game's menus with the shared paint helper `tools/common/ui_paint.*`, which the setup uses as well. It is scaled to the monitor's dpi, every button can be reached with Tab and pressed with Enter or Space, and Escape closes it.

We never download Red Alert 2 or Yuri's Revenge files. Package files are copied from the player's own copy of the game.

## When the window opens

- When a required package is missing, unless the run is `/QUIET`, `/CHECKONLY` or `/NOCONTENT`.
- With `/CONTENT`, whatever is installed.
- From the game's start-up failure message in an installed copy, with the button Game files, which runs `OpenYR.exe /CONTENT /NOGAME`.
- From the Start Menu entry "OpenYR game files", which runs `OpenYR.exe /CONTENT /NOGAME`. The setup writes it with the other shortcuts and the uninstaller removes it. An update removes the entry "OpenYR content and mods" that earlier setups wrote, and the uninstaller removes either.

With `/CONTENT /NOGAME` the window is a way in on its own, also while the game runs: closing it ends the run and nothing starts, and Play OpenYR does not start the game.

Play OpenYR starts the game. Closing the window ends the run.

A launcher with no `content.ini` beside it logs that and goes on without the window.

## Where files go

| What | Where |
| --- | --- |
| Package files | The install folder, beside `OpenYRGame.exe`. The game looks there before any other folder. The player's own copy of the game, named by `DataDirectory=`, is read and never written. |
| Mods | `Mods\<folder>` in the install folder, beside `OpenYRGame.exe`. The game reads it before the `Mods` folder of the data directory. The game's Options > Mods page installs into it. |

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
| `Needs` | Comma-separated mod ids. A mod whose needs are not installed has Play unavailable and the row says what is missing. For a submod or mission pack the first id is the mod it goes on. A need that names the entry itself is dropped; in the mod list a need must also be a safe id, each is kept once, and at most four are read. |
| `Type` | What the mod is for: `total` (a total conversion, a game of its own), `submod` (changes a total conversion) or `missions` (a mission pack: adds missions to a total conversion, or to Yuri's Revenge when `Needs` names none). Anything else, or no `Type`, is an ordinary mod. The Mods page uses it for a mod installed without a `Type` in its `mod.ini`, and Browse shows it. Mental Omega is `total`; the Gedo Edition is a `submod` that needs it. |
| `Website`, `ModDB`, `Community` | `https://` links, shown in this order. Install opens the ModDB page when the mod has no download; with no ModDB page it opens the first link. |
| `DownloadUrl`, `DownloadSize`, `DownloadSha256` | The download. All three are required together. The URL is `https://` or an absolute local path (used by the tests). |
| `Tested`, `ApproxSize` | Only the mod list reads them: `Tested=yes` shows Tested with OpenYR, and `ApproxSize` is the size in bytes shown when the entry has no download. |
| `UnpackedLimit` | The most the zip may unpack to, in bytes. The default is 16 GB. |

A mod unpacked into `Mods` by hand is detected as installed without any of this. The state check also detects a mod in the `Mods` folder of a separate data directory, and reads its version there. A mod in both places is detected from the install folder. Update and Install always write to the install folder, which then takes precedence over the older copy; the older copy is not touched.

## Installing a mod from a download

The mod install code is in `launcher_content.*`, which the game links; the launcher has no window for it. `/INSTALLMODFILE` (below) runs the file install without a window.

1. The zip goes to `Mods\openyr-download.tmp\<id>\package.part` in the install folder. A partial file from an earlier try is continued with a range request; a server that cannot send a range restarts the file. Each try that fails is repeated up to three times.
2. The size and SHA-256 must match the data file. A mismatch deletes the download and fails.
3. The zip is unpacked in the same `openyr-download.tmp\<id>` folder, on the same drive as `Mods`. An entry that would leave the folder (`..`, a drive or a rooted path) or a total over the limit fails the whole unpack. A zip with one top folder is taken from inside it.
4. The folder is swapped in as `Mods\<Folder>`. An installed folder is moved to `old` in the staging folder first and put back on any failure. When the new folder cannot be renamed it is copied, and `placing.txt` stands in the staging folder until the copy is whole. The next start then removes a half-copied mod and puts the old one back; it deletes the old copy only when a whole mod stands in `Mods\<Folder>`. `target.txt` names that folder, so this also works for a mod the data file does not list.
5. On success the download folder is removed. After a failure or a cancel, only the partial or verified download stays, for the next try; the installed mod is untouched. The caller sees the stage and percentage and can cancel. The install runs on a worker thread (`WorkerType` in `launcher_content.h`) while the window keeps handling messages, so a long download, check or unpack never freezes the caller's window, and a cancel reaches the job at once.

The download keeps the launcher's rules: `https://` only, TLS 1.2 or later, no redirect to `http://`, and a stop at the size the data file gives.

## Installing a mod from a file

A mod with no `DownloadUrl` is installed from a zip file or an unpacked folder the player already has.

1. A zip goes through the same unpack as a download, with the same checks: an entry that would leave the folder or a total over `UnpackedLimit` fails the whole install. A folder is copied under the same size limit; links in it are skipped.
2. The mod root is the top of the zip or folder when it holds `mod.ini`, otherwise its single top folder when that holds `mod.ini`. If neither holds one, the mod's own files decide: when the data file gives the mod `Marker=` files (any one) and a manifest, the folder within three levels that holds a marker file becomes the root, and OpenYR writes its `mod.ini` there from the manifest (`Ini.<Section>.<Key>=<value>` lines of the mod's entry in `content.ini`, the only copy of the template). The official Mental Omega and Gedo downloads have no `mod.ini`, so they install this way. With no `mod.ini` and no marker file the install is refused, naming the expected files, and nothing changes.
3. Only the mod's own files are kept. A player's own Mental Omega folder also holds a mission pack, client files, saves and more, and those stay out of `Mods\<Folder>`.

   The `[Files.<Id>]` section of the mod's entry in `content.ini` lists the files of the mod (one `File=` line each: a path below the mod folder, with `*` and `?`, case ignored). A folder is filtered while it is copied, and the chosen root is filtered once more by its exact paths; a zip is filtered after unpacking. `mod.ini` always stays. The install log names every skipped file and counts them. `Require=` lines of the mod's entry name files that must be among the kept ones; if one is missing the install is refused, naming it, and the installed mod stays. A mod with no `[Files.<Id>]` section is installed as a whole.

   Mental Omega's list covers both layouts of the official download: the loose mod folder and the CnCNet client folder players have, where the mod's files sit among the game's, the client's and other packs'. From the client folder it takes `INI\*` (the lobby's modes, options and map code), the files of `Resources\` by name (the client art and ini files a mod menu theme can read, not its programs or renderer files), `MapsMO\*.map`, `expandmo*.mix`, `mapsmo03.mix`, `movmo03.mix`, `multimo.mix`, `thememo.mix` and `RA2MO.ini`. The game opens a map by its name in the mod folder, not in `MapsMO\<kind>\`, so the `Flatten=MapsMO\*.map` line of the mod's entry moves those maps up to the top of the mod folder as it installs.

   The list leaves out `Client\`, other mission packs, the game's own files (`ra2*.mix`, `expandmd*.mix`, `movies*.mix`, `maps*.mix`, `language*.mix`), saves, screenshots and programs.

   The lists for Mental Omega 3.3.6 and the Gedo Edition are generated from the official files by `scripts/gen_mod_files.py` (names only; its header gives the Mental Omega command line), so a new official version is one run of the script. The same filter applies to every way of installing a mod from a path; the file work is `setup::Keep_Matching_Files` in the shared file layer.
4. The mod root is swapped in as `Mods\<Folder>` as for a download: an installed folder is moved aside and put back on any failure.

**Adding to an installed mod** (`InstallOptionsType::Add`, the Mods page's Add files button) takes a part that is not a whole mod: a patch or a music pack. The part is unpacked and filtered as above, without the `Require=` check and without writing a `mod.ini`. In the staging folder the installed files are hard-linked (copied where the drive cannot link), the new files take the place of the links of the same name, the `Require=` check runs on the result, and that folder is swapped in as in step 4. The installed folder is not written to.

A part with no `Marker=` file and no `mod.ini` is matched to the installed mod whose `[Files.<Id>]` list names the most of its files (`Identify_Addition`). A part that names none of an installed mod's files is refused.

A player can also put the folder in `Mods\<Folder>` by hand; the mod then counts as installed.

## Installing from the Mods page

The game installs mods itself: the Mods page (`code/ui/screens/mods`) lists the mods of `content.ini` that are not installed and offers Install from zip..., Install from folder..., and the mod's download or page. `code/modinstall.h` runs the calls described above (`Install_Mod`, `Install_Mod_From_Path`) from the library `OpenYRLauncherContent`, which the game links, on a worker thread that goes on when the page closes. One install runs at a time.

The player picks a file, not a mod, so `Identify_Mod` works out which mod it holds. A mod of the data file is known by its `Marker=` files; a file that holds the markers of two, such as a client folder with Mental Omega and Gedo, counts as the one selected in the list. Any other mod needs a `mod.ini` at the top or in the single top folder, and installs whole, under the name of that folder, the chosen folder or the zip. An install over a mod that is in force is refused, because the game has its archives open; an install over any other mod asks first.

### Mission packs without a mod.ini

`Identify_Pack` (`tools/launcher/launcher_pack.h`) recognises a mission pack in a zip or folder from its contents and returns a `PackPlanType`: the `ModType` to install it with, the games it fits, its mission maps and what it leaves out.

- A pack has mission maps (`[Basic] Player=`), a mission list or numbered expansion archives. Its top folder is the deepest one that holds them all. Its name comes from its own `mod.ini`, that folder, or the zip without the date and number a cloud folder or browser adds.
- Each game gives name patterns: Yuri's Revenge its own, and a total conversion those of the `[Files]` and `[Archives]` keys of its `mod.ini` (`Pack_Game_Names`). The games whose patterns match the pack's files are the ones it fits. Nothing names a pack or a game in the code.
- Programs are never unpacked, for any mod (`Is_Program_File`), and the original launcher's folders and files are left out.
- The `mod.ini`, and the `INI\Battle.ini` of loose maps, are written in the staging folder (`ModType::Added`) before the swap, so a failure leaves nothing.

`code/modinstall.h` runs the look on a thread (`Pack_Look_Begin`, `Pack_Look_Take`). `UI_Pack_Install` (`code/ui/screens/packinstall`) is the one window of the mission browser and the Mods page: `UIPackInstallPresenterClass` asks a question only when the look leaves something open. When two games fit, the running one is taken if its rules have every object on the pack's loose maps. A pack with archives only gets its list after the install (`Pack_Write_List`), from the battle file in its archives or from the campaign maps of the game it replaces; one with neither is removed again. `Dropped_File_Take` (`code/droppedfile.h`) gives the screens a file dropped on the window.

Tests: `Test_Packs` in `tests/launcher`, `tests/packinstall`, `Test_Pack_Changes` in `tests/missionbrowser`, `pack-install.txt` and `pack-install-questions.txt`. `ui drop <path>` drops a file on the window.

`ui modsource <path>` in a menu script gives the next Install button its path, so `tests/autotest/settings-mods-install.txt` runs an install without the file dialog. It installs `tests/autotest/mods-install`.

## Kinds of mod on the Mods page

The page shows one tree. Yuri's Revenge and each total conversion have a round button (one is chosen at a time); submods have check boxes, indented under their game, and mission packs stand beside them without one (the page's button reads Remove for them); ordinary mods come last under "Other mods". The kind is always written in words on the row and in the details, and a mod that can be installed but is not keeps its place with "Not installed". With no total conversion, submod or mission pack anywhere the page stays a flat list.

A mod declares its kind in its own `mod.ini` (`[Mod] Type=` and `For=`, the folder name of the game it goes on; see the mod.ini manual page), or the page takes it from the `Type` and first `Needs` of the entry with the same folder in `content.ini` or the mod list (`Mod_Kinds`). `mod.ini` wins. The rules live in `ModChoiceClass` (`code/modchoice.cpp`):

- One main game: choosing a total conversion, or Yuri's Revenge, turns the other total conversions off with their submods.
- Turning on a submod also chooses its game; if that game is not installed it cannot be turned on and the status line says what it needs.
- Submods of one game combine. The saved order is the total conversion, its submods, then ordinary mods, each in the player's order. A mission pack is not turned on or off here: every installed pack of the running game is in the mission list. A list from an older build that names a pack keeps it, ahead of the submods. `Mods=` is still the plain comma list.
- Move Up and Down work among the submods of one game and among ordinary mods.
- A `Mods=` list that breaks the rules is shown as written with a note on the row, and is rewritten only once the player changes something. A mod only the command line names stays on, and a change that would turn it off is refused.
- A submod that names no mod, itself, or a mod that is no total conversion is an ordinary mod; a mission pack that names itself goes on Yuri's Revenge.

`ModClass` (`code/mods.h`) carries `Kind`, `For` and `Declared` for each mod in force; `Apply_Mod_Kinds(Mod_Kinds())` fills in those the data files name. The mission browser lists the missions of every installed pack for the running game on its Custom side ([the manual](../manual/content/formats/mod-ini.md#mission-packs)).

The mission browser reads each installed mission pack's battle file, mission list and grouping from the pack's own folder (`ModClass::BattleFile`, `Installed_Mission_Packs`) and shows the packs' missions on its Custom side, the game's on its Campaign side. A campaign of a pack carries its folder (`CampaignClass::Pack`) and is named `<pack number>.<section>`. `Installed_Mission_Packs` (`code/mods.h`) holds the packs of the running game, in `Mods=` or not. `Pack_Content_Use` (`code/packcontent.h`) makes one pack's files the content in force when a scenario starts, restarts or loads (`Use_Campaign_Files_Of`, `Saved_Pack`) and the game's own at the main menu (`Leave_Pack_Content`): the folder goes first in the file search, the startup archives are attached in the order a start with the pack would mount them, the string table is swapped, and `Read_Game_Data_Again` reads the rules, art, AI, sounds and music. `PackFilesScope` does the files and strings only, for a look from a menu. Archives stay in memory until the game ends, so nothing fetched from one goes stale. `Apply_Mod_Kinds` runs at start-up for mods with no `Type`. Tests: `mission-packs.txt`, `mission-packs-none.txt`, `mission-packs-mo.txt`, `mission-packs-theme.txt` and `mission-packs-play-alpha|beta|gamma.txt` (three made-up packs in `tests/autotest/mission-packs`, two with a `MISSION01.MAP`), `mission-packs-clash.txt` (two packs that change the same rules, art, texts and archive) and `mission-packs-mo-skirmish.txt`, `tests/missionbrowser`, `tests/missionprogress`.

Tests: `tests/mods` (`Test_Kinds`, `Test_Kind_Rules`, `Test_Kind_Command_Line`, `Test_Kind_Broken_Lists`) for the rules, `settings-mods-kinds.txt` for the page, `mods-kinds-missions.txt` for a pack's missions in the mission browser, and `mods-kinds-real.txt` for Mental Omega with the Gedo Edition. `ui modsmake <folder>` copies the made-up mods of `tests/autotest/mods-kinds` into the Mods folder and `ui modsmake clean` removes them.

## Browsing mods in the game

The Mods page has a Browse mods... view that lists mods from our own mod list, with a search box. Each row shows the name and version, and Installed or Update available when the Mods folder has the mod. The details show the author, version, size, description, the links, and Tested with OpenYR or Not tested yet. A Type selector beside the search (All, Total conversions, Submods, Mission packs, Other) narrows the list, each row names its kind in words, and the details say "Submod of <name>" or "Mission pack for <name>". Getting a submod or mission pack whose game is not installed says which one to get first; it can still be downloaded.

The list is `tools/launcher/modlist.ini`, a copy of which ships beside `content.ini`. It uses the entry format of `[Mod.<Id>]` above, plus a `[List]` section with `Version=<number>`, and the keys `Tested=yes` and `ApproxSize=<bytes>` (shown as the size when there is no download). It lists only mods that `content.ini` lists. `[List]` `Url=` in `content.ini` is the https address of the online copy.

When Browse opens, the game fetches the online copy on a thread and shows the copy with the highest `Version` among the online, saved and shipped ones, the online copy first on a tie. A usable online copy is kept as `modlist-saved.ini` beside the game unless the saved copy is newer. An address that does not answer, or a copy that is too large, has no `[List] Version`, or is not text, leaves the other copies in use and the line under the list says why.

The list is read as untrusted text (`Parse_Mod_List`): at most 256 KB and 200 entries; ids of 1 to 40 letters, digits, `-` and `_`; a `Folder` that is a single folder name; names and descriptions cut to 60 and 240 characters with control characters removed; only `https://` links; and a download only with an `https://` address, a size and a SHA-256. An entry that breaks the id or folder rule is dropped and logged as `MODS list ...`; one with a bad link or download keeps its other fields.

Get installs the entry's direct download when it has one. Otherwise it opens the mod's page (ModDB, else its first link) in the player's browser. The game never contacts ModDB itself. While Browse is open the game then watches the Windows Downloads folder (the known folder, read with `SHGetKnownFolderPath`) twice a second for a file that was created after Get was pressed, is not a browser's unfinished file (`.crdownload`, `.part`, `.tmp` and similar), and has kept its size and time for 1.5 seconds. A finished `.zip` is offered by name and size, and nothing is installed, opened or deleted until the player presses Install; Not now leaves it alone. The offer then goes through the same checks as Install from zip. A `.7z` or `.rar` is not opened: the page says to unpack it and press Install from folder. An `.exe` or `.msi` installer is never run: the page says so and points to Install from folder. Install from zip... and Install from folder... stay as they were.

Tests: `ui modlist <path or https address>` points Browse at another list and logs the links it would open instead of opening them (`ui modlist forget` deletes the test copy of the saved list), `ui moddownloads temp` watches a new temporary folder, and `ui moddrop <file>` then `ui moddrop finish` plays a browser's download into it. `tests/autotest/settings-mods-browse.txt` walks the list, the search, Get, the wait, the offer and an install; `settings-mods-browse-lists.txt` covers a missing, a broken, a good and a saved list; `settings-mods-kinds-browse.txt` covers the kinds and the Type selector. `OPENYR_TEST_LOOPBACK_HTTP=1` lets the list address be `http://127.0.0.1:<port>/...` for a local server.

## ModDB

The shipped entries for Mental Omega and Mental Omega Gedo Edition have no `DownloadUrl`. Install opens the ModDB page in the default browser, and an install from a file takes what the player downloads there. We add a download only after ModDB's terms allow an automated download and the mod's team agrees.

## Switches

| Switch | Effect |
| --- | --- |
| `/CONTENT` | Opens the window even when nothing is missing. |
| `/NOCONTENT` | Does not open the window this run. |
| `/CONTENTSTATE` | Writes every package, source and mod with its state to the log and standard output. No window; the launcher exits. |
| `/CONTENTDATA=<file>` | The data file for this run. |
| `/CONTENT /NOGAME` | Opens the window and starts nothing, also while the game runs. The Start Menu entry uses it. |
| `/INSTALLMODFILE=<id>,<zip or folder>` | For the scripts that check installs: installs that mod from the file with no window, logs the result and ends the run. |
| `/IDENTIFY=<folder>` | Writes the `Id=` lines for the package files in the folder. |
| `/CONTENTSHOT=<file.png>` | For the tests: saves a picture of the window once it is drawn, then closes it. The window is not shown on screen and never takes the focus. |
| `/CONTENTTALL` | For the tests: opens the window tall enough to show every row. The default height fits a 1080p screen and the list scrolls. |

## Tests

- `LauncherContentTests` (ctest `launchercontent`) covers the data file, the state of packages and mods, source identification with fake folders (verified, not verified, a mismatch, a browsed folder), copying (copy, link, keep, replace, cancel, a known digest), unpacking (folders, an entry that leaves the folder, a limit), the mod install against local files (success, update, bad checksum, wrong size, a bad zip, cancel and resume), the install from a zip or folder (top folder, files at the root, an entry that leaves the folder, no `mod.ini`, the limit), the worker thread that runs the mod install (its own thread, the newest progress line, cancel, and the wait on drop), and the actions of a mod row, including a mod with no download and no link.
- `launcher_content_e2e.ps1` (ctest `launcher_content_e2e`) runs `OpenYR.exe` against fake folders: the state report, `/IDENTIFY`, the window drawn to a picture, the runs that must not show it, the install from a file with no window, and a missing data file.

The buttons, the folder dialog, the links and the picture's contents are checked by hand.

## When an install fails

The setup, the update patch and the mod install share one file layer (`tools/setup/setup_files.*`, design in [INSTALLER_REWORK.md](INSTALLER_REWORK.md)):

- Before anything is written a pre-flight check tests that the folder can be written (a probe file), that the drive has room, that the path is short enough for the game (259 characters), that the sources can be read and that OpenYR is not running from the folder. Every problem is reported at once, in words, and nothing is changed.
- A move or a delete retries for about five seconds when an antivirus scan or another program holds the file. A folder that cannot be renamed (held files, another drive) is copied, checked and the old one removed.
- Files are staged inside the install folder (`Mods\openyr-download.tmp` for mods), on the same drive as their destination.
- A failed setup puts back the files it replaced and removes the ones it added. The install record is written last, so a stopped install is simply run again.
- Every run appends to `Logs\install-<date>.log` in the install folder (or `%TEMP%\OpenYR-install-<date>.log` when the folder cannot be written). Error messages name the log.
