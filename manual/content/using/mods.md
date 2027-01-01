---
title: Mods
summary: A mod is a folder of game files that the game searches ahead of its own, with optional overlays for the rules, art and AI files.
category: configuration
source_files:
  - code/mods.cpp
  - code/modchoice.cpp
  - code/cdfile.cpp
  - code/deploymentconfig.cpp
  - code/gamedirs.cpp
  - code/init.cpp
  - code/saveload.cpp
  - code/startup.cpp
  - code/ui/screens/mods/uimods.cpp
  - code/ui/screens/mods/uimodsdlg.cpp
  - code/ui/screens/packinstall/uipackinstall.cpp
  - code/packcontent.cpp
  - docs/LAUNCHER.md
related:
  - type: format
    id: mod-ini
  - type: format
    id: opents-ini
  - type: command
    id: launch:mod
  - type: using
    id: game-data
---

A mod is a folder of files that the game reads ahead of its own. A file in a mod's folder replaces the game's file of the same name, whether the game's copy is loose or inside an archive, except for the data the game reads only from cached archives. A mod can also carry a [`mod.ini`](/formats/mod-ini/) that names overlays: INI files read over the rules, art and AI files, which change only the keys they write. A mod that replaces the game's data wholesale names its own base files and expansion archives there instead, as a total conversion does.

## Choosing mods

Choose mods on the [Mods screen](#the-mods-screen), list them in [`Mods=` in `RA2MD.INI`](/keys/mods/) or [in `OPENTS.INI`](/formats/opents-ini/#the-mods-it-starts-with), or name each one with [`-MOD=`](/using/command-line/mod/) on the command line:

```text
OpenYRGame.exe -MOD=HighTech -MOD="D:\Mods\Map Pack"
```

The game takes the mods the list names first, then the command line's mods in the order given, and reads them in that order. The list is the player's `Mods=` under `[Options]` in `RA2MD.INI` when the file has that key, and otherwise the `Mods=` under `[Paths]` in `OPENTS.INI`, which a deployment can ship as a default. A player's list replaces the deployment's; it does not add to it, and `Mods=,` in `RA2MD.INI` turns off every mod the deployment lists. Where two mods hold the same file or write the same key, the later mod's version is used. The mods are chosen at startup and stay in force until the game exits.

A name is a folder inside a `Mods` folder, so `HighTech` is `Mods\HighTech\`. The game looks in the `Mods` folder of the game's own directory first, then in the `Mods` folder of the game data directory, which is the one [`-DATADIR`](/using/command-line/data-directory/) names. When a mod of that name is in both, the game's own copy is used and the debug log says so. The two are one folder when no data directory is named. A path that starts with a drive letter or a backslash names the folder directly.

- A mod whose folder does not exist is skipped, and the debug log names the folder it looked for.
- A folder named twice is used once, in the position where it was first named.

### Kinds of mod

A mod is one of four kinds, set by `Type=` and `For=` in its [`mod.ini`](/formats/mod-ini/):

- A **total conversion** (Mental Omega, say) is a game of its own. One is chosen at a time, or none, which is Yuri's Revenge.
- A **submod** (the Gedo Edition) changes a total conversion and goes on it.
- A **mission pack** adds missions to a total conversion, or to Yuri's Revenge when it names none. It is always on with its game and counts only in [its own missions](#mission-packs).
- Any other mod is an ordinary mod and goes with any of them.

The saved order is the total conversion, its submods, then the ordinary mods; `Mods=` stays a plain comma list.

### The Mods screen

**Options**, then **Mods**, on the main menu opens a list of every folder in the `Mods` folders of the game's own directory and the game data directory, together with the mods the list names and the mods the command line names. Each row shows the mod's name from its [`mod.ini`](/formats/mod-ini/), or its folder's name, and selecting a row shows the mod's description and folder. A ticked mod is on. The mods the game can read are numbered in the order it reads them, so each mod overrides the ones above it.

- When a total conversion, submod or mission pack is installed the list is a tree. Yuri's Revenge and each total conversion have a round button, and choosing one turns the other total conversions off with their submods. Submods have check boxes and stand under their game; turning one on chooses its game, and a mod whose game is not installed cannot be turned on. Ordinary mods are listed last under *Other mods*. Every row says its kind in words.
- Tick a mod, or select it and choose **Turn On**, to add it to the end of the list. Untick it, or choose **Turn Off**, to take it out.
- Mission packs stand under their game without a check box, and say *In mission list* while that game is chosen. **Remove** deletes the selected one after a question.
- **Move Up** and **Move Down** move the selected mod among the mods of its kind: the submods of one game, or the ordinary mods.
- A `Mods=` list that breaks these rules is shown as it is, with a note on the row, and is rewritten only when you change something. The game itself reads whatever the list says.
- Until OK is pressed, the status line says that the list has changed and takes effect when the game starts again.
- **OK** writes a changed list and shows a message that the change takes effect after a restart. The mods in force stay the same until the game starts again. **Cancel** discards the changes.

A mod only the command line names is marked *command line*. It stays ticked, cannot be moved, and is never written to the list, so it is on only while the game is started with its `-MOD=`. A listed mod that the command line also names keeps its listed place; turning it off moves it below the listed mods, where the command line puts it.

A listed mod whose folder does not exist is marked *not found* and has no number. It stays in the list until it is turned off. A folder whose name holds a comma or a semicolon, or starts or ends with a space, cannot be turned on, because the list cannot hold that name; rename the folder to use it.

OK writes the list as `Mods=` under `[Options]` in the player's `RA2MD.INI`, which is in the [user data directory](/using/game-data/#keeping-the-data-somewhere-else) when [`-USERDIR`](/using/command-line/user-directory/) names one. The file's other settings are kept, and the game data directory is never written to, so players who share one data directory keep separate lists. Turning every mod off writes `Mods=,` rather than removing the key, so the choice overrides a list in `OPENTS.INI`. If the file cannot be written, the screen stays open and names the file.

### A start that does not finish

A start with mods can end before the title menu: the game crashes, it cannot start, or its process is ended. The next start then names the mods and asks whether to start without them. **Start without mods** writes `Mods=,` to `RA2MD.INI`, leaves this run's `-MOD=` mods out too, and deletes nothing; turn the mods on again on the Mods screen. **Keep mods** starts with them as before. Closing the window while the game starts is not a failed start, and a start with `-SPAWN` is never asked.

### Installing a mod

A mission pack installs with one click and no restart: see [Mission packs](#mission-packs). The steps below are for every other mod. Dropping a zip or a folder on the Mods screen does the same as the two install buttons.

The Mods screen installs a mod from a zip file or an unpacked folder. Mods the game knows, such as Mental Omega, are listed even when they are not installed, at the end of the list and marked *not installed*.

1. Get the mod. For a mod marked *not installed*, select it and choose **Open page...** to open its page in your browser and download it there, or **Download** when the game can fetch it itself.
2. Choose **Install from zip...** and pick the file, or **Install from folder...** and pick a folder that is already unpacked. The game reads zip files only, so unpack a `.rar` or `.7z` file first.
3. Wait for the progress bar. **Stop** cancels the install and leaves everything as it was. Leaving the screen does not stop the install.
4. Tick the mod, press **OK**, and restart.

The mod goes in the `Mods` folder of the game's own directory. A mod the game knows gets its usual folder and, when the download has none, a `mod.ini`. Any other mod needs a [`mod.ini`](/formats/mod-ini/) at the top of the zip or in its single top folder; its folder in `Mods` is named after that top folder, or after the zip or chosen folder when the files are at the top. Anything else is refused with the reason, and nothing changes.

When the mod is installed already, the screen asks what to do with the installed copy:

- **Add files** puts the zip or folder on top of it: new files are added and files of the same name are replaced.
- **Replace** removes it and installs the chosen copy, which must be a full one.

A mod that comes in parts, such as a full download, a patch and music packs, is installed one part at a time: install the full download first, then choose **Install from zip...** for each other part and press **Add files**. A patch or music pack that names none of a mod's own files cannot be added this way.

A mod that is on cannot be changed, because the game is using its files: turn it off, restart, and install then. If an install fails, the old copy is kept, and the message names the log in the `Logs` folder.

**Game files...** opens the launcher's window that copies missing Yuri's Revenge files from your own copy of the game.

## Mission packs

### Adding a pack

1. Download the pack's zip.
2. Open the mission list (**Single Player**, **Campaign**), choose **Custom**, press **Add pack** and pick the zip. The window opens in the Downloads folder. Dropping the zip, or an unpacked folder, on the mission list does the same.
3. The pack is unpacked and its first mission is selected. Press **Start**.

The pack needs no `mod.ini` and no particular layout. The game looks for missions and mission lists in the zip, in any sub-folder, and also takes a zip with nothing but loose mission maps. It leaves out programs and the files only the original launcher uses, and says how many under the buttons. Nothing from a zip is ever run.

A window asks only what the game cannot know:

- **Which game?** The files fit more than one installed game, or none.
- The game it is for is **missing**. The pack can be added anyway, and its missions are listed once that game is installed and chosen.
- It is **already installed**. *Update* replaces its files and keeps a name given with *Rename*; *Keep both* adds it a second time under another name.
- There is **too little space** on the drive.
- It is for **another game**, such as Mental Omega while Yuri's Revenge runs. *Restart now* starts that game.

**Stop** ends the install. An install that fails or is stopped leaves nothing behind. A `.7z` or `.rar` file, and a zip with a password, must be unpacked first; drop the folder then.

### Choosing and removing a pack

The drop-down on the *Custom* side lists *All packs* and each installed pack for the running game, with the number of missions and how many are won. The game remembers the pack chosen and the last mission of each. **Rename** and **Remove** change the chosen pack. Remove deletes its folder from `Mods` after a question; saved games and the record of won missions stay.

Any number of packs can be installed for one game. A pack's rules, art, sounds, texts and archives are read when one of its missions starts and put back at the main menu, so packs do not disturb each other, the game's own missions, skirmish or multiplayer. [What a pack changes](/formats/mod-ini/#what-a-pack-changes) has the details.

### Making a pack

A zip with the mission maps, a mission list and the pack's archives is enough. These help the game to recognize it:

- Put a list in `INI\Battle.ini`, in the format of the original launcher, or a battle file in an archive. Without a list the maps are listed in the order of the numbers in their names, each by the `Name=` of its `[Basic]` section. A map counts as a mission when that section names a `Player=`.
- Number the archives with the prefix of the game the pack is for, such as `expandmd61.mix` for Yuri's Revenge. The prefix tells the game which one that is.
- Add a [`mod.ini`](/formats/mod-ini/#mission-packs) with `Type=missions`, `Name=` and `For=` to leave nothing to be worked out.

## What a mod folder holds

A mod folder can hold any file the game looks for in its search order, such as INI files, maps and archives. The game looks for a file in the player's own directory first, then in the mods' folders, last mod first, then in its own directories; [`OPENTS.INI`](/formats/opents-ini/#the-order-files-are-searched-for-in) gives the full order. A search by pattern, such as the one that lists maps, also covers the mods' folders.

Data the game reads only from a cached archive, such as palettes and many shapes, is not replaced by a loose file in a mod folder. Ship such files in an `ECACHE` archive in the mod's folder instead; [MIX archives](/formats/mix/#caching) covers which files this applies to. A mod's archive replaces any archive of the same name, so give a mod's `ECACHE` and `EXPANDMD` archives numbers the game and the other mods do not use.

PNG sprite sheets are found like any other file, so a mod can add a sprite sheet for a new type or replace the frames of an existing shape.

To replace a whole file, put a file with its name in the mod's folder. To change some keys of the rules, art or AI file, use an overlay, which keeps the rest of the file and any other mod's changes.

:::caution[Do not name an overlay after a file the game reads]
A mod's folder is searched for every file, so an overlay named `RULESMD.INI` also replaces the game's whole rules file. Give each overlay a name the game does not read, such as `rules.ini` when the rules file is `RULESMD.INI`.
:::

## Checking which mods are active

At startup the debug log lists each active mod with its folder and overlays, then the number of active mods. Each overlay is logged again when it is read:

```text
[Mods] Mod 1: High Tech, folder D:\Game\Mods\HighTech\
[Mods]   rules overlay D:\Game\Mods\HighTech\rules.ini
[Mods] 1 mods active.
[Mods] High Tech: read D:\Game\Mods\HighTech\rules.ini.
```

## Saved games

A saved game records the folder names of the mods that were active when it was saved. A save made under different mods still loads, but its rules come from the save while its art and every other file come from the mods active now, so load a save with the mods it was played with. When the lists differ, the message list shows both after the load and the debug log records them:

```text
[Mods] The save was made with mods "HighTech"; the mods in force are "".
```

The folder names are compared without regard to case. A save from a build that did not record mods loads without the comparison.

## Limits

- The [mod check](/systems/mod-check/) refuses a player who joins a LAN game with different mods from the host's, but it does not cover games started from a launch file. Give every player in such a game the same mods in the same order; players whose mods differ can go out of sync.
