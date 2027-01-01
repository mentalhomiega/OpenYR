---
format_id: save-games
title: Save games
summary: Stores versioned OpenYR game state in `.SAV` and `.NET` files.
kind: binary
extensions:
  - .SAV
  - .NET
role: persistence
source_files:
  - code/autosave.cpp
  - code/conquer.cpp
  - code/deploymentconfig.cpp
  - code/desyncdlg.cpp
  - code/event.cpp
  - code/goptions.cpp
  - code/init.cpp
  - code/loaddlg.cpp
  - code/mainloop.cpp
  - code/mpload.cpp
  - code/netdlg.cpp
  - code/savefile.cpp
  - code/saveload.cpp
  - code/savemgr.cpp
  - code/savestream.cpp
  - code/savever.cpp
  - code/scenfile.cpp
  - code/abstract.cpp
  - code/objtype.cpp
  - code/unittype.cpp
  - code/ambient.cpp
  - code/voc.cpp
---

A saved game is a file in a format specific to OpenYR: `.SAV` for campaigns and skirmishes, and `.NET` for [games against other machines](#numbered-multiplayer-saves). Each file begins with a fixed header and a table of the details the load dialog lists a save by. The game state follows as one block, compressed when compression makes it smaller. The load dialog reads only the header and the table to list a save.

The game writes each save under a temporary name and moves it into place once every byte is on disk, so an interrupted save leaves the previous file intact.

## Where the files are

Every saved game is kept in a `Saved Games` folder, beside the game or inside the [user directory](/using/game-data/) when one is named. The game creates the folder when it first needs it. Saving, loading, listing and deleting all use this one folder. Unlike game data files, a saved game is never searched for in other folders. A client that browses saved games should read this folder, whichever layout the game was installed in.

The save dialog names a new save `SAVE` followed by four random hexadecimal digits, and picks again if a file already has that name. Saving over a listed game reuses that game's file name. A multiplayer save uses a [numbered name](#numbered-multiplayer-saves) instead and never appears in the campaign or skirmish list.

The random map generator keeps the settings a player saves in the same folder, under other names. The settings file for a random map played in a match is not kept there. It is written with the game's other files so that the host can send it to the other players.

## When the file is written

In a campaign or skirmish, the save dialog writes the file at once, while the dialog has the scenario paused. If the save fails, the dialog shows an error box and stays open.

In a game against other machines, the Save button in the options menu sends a `SAVEGAME` command to every machine. When the command executes, each machine makes the save at the end of that frame, after the objects destroyed during the frame have been removed. The game waits while the state is collected. A timed save is then compressed and written to disk while the game goes on; a player's save is on disk before the game goes on. Several save commands in one frame produce one save.

The [Create Autosave](/mapping/actions/taction-create-autosave/) trigger action requests an automatic save. The save is written at the end of the frame in which the action runs, under the names and descriptions given in [Automatic saves](#automatic-saves). A trigger save posts a message only when it fails.

The action works even when timed saves are turned off, including in a game against other machines. Several requests in one frame produce one save. Nothing is saved while a recording plays back.

In a game against other machines, a trigger save or timed save written in the frame of a player's save command joins the player's save. That save keeps the player's description, saving box, and `Game saved.` message.

In a game against other machines, players can no longer save for the rest of the match once a human player leaves or loses their connection. A save still waiting to be made is cancelled, and the options menu grays out its Save button. [Timed saves](#timed-saves-against-other-machines) go on in a match started from the LAN lobby or an online room; in a match a client launched they stop too. Saving is allowed again when a new game is selected and started, or when the [master](/systems/out-of-sync-recovery/#the-master) [loads a save of the match](#loading-during-a-match).

A save reports its outcome in the message list. A save the player asked for shows `Game saved.` or `The game could not be saved.` The line appears at the end of the frame, so a save made from the menus is reported once the player is back on the map. In a game against other machines, each machine reports the file it wrote. The [random map generator](/systems/map-generation/) is the exception: its save dialog confirms with a box, since it saves settings, not a game, and runs with no scenario loaded.

## Automatic saves

The game also saves at a fixed interval. A game started from the menu uses [`AutoSaveMinutes`](/keys/autosaveminutes/), counted in minutes of play, and a [client-launched](/formats/spawn-ini/#automatic-saves) game uses the interval in its launch file. In a campaign or skirmish the interval starts over after every completed save, whoever requested it. In every game it starts over whenever a scenario starts, restarts or is loaded. A new, restarted or resumed game therefore waits a full interval before its first automatic save.

When the interval runs out, `Auto-saving...` appears in the message list. The save is written at the end of the next frame, after that line has been drawn. The same line then changes to `Game auto-saved.` or `The game could not be auto-saved.`, so a timed save leaves one line in the list whatever its outcome. In a game against other machines, the `Auto-saving...` line is not replaced when the save [joins a player's save](#when-the-file-is-written), or when saving is disabled or a load is scheduled before the save is written.

A campaign writes `AUTOSAVE1.SAV` through `AUTOSAVE5.SAV` in turn and then starts again at `AUTOSAVE1.SAV`. A skirmish does the same with `AUTOSAVE_SKIRMISH1.SAV` through `AUTOSAVE_SKIRMISH5.SAV`, and the two sequences advance independently. Each file is described as `Auto-Save N: ` followed by the [game's name](#what-a-save-is-called), where `N` is the file's number, so the list tells it apart from a save the player named.

Every save records the next number of both sequences, and loading a save continues both from there. Otherwise the game keeps its place in each sequence for as long as it runs. When the program starts, each sequence begins at the first number that has no file, or at the oldest file when all five exist. A new game started from the menu therefore continues where the last automatic save left off and does not overwrite it. A client-launched game starts at the numbers its launch file names.

### Timed saves against other machines

A match started from the LAN lobby or an online room saves itself too. The host's [`AutoSaveMinutes`](/keys/autosaveminutes/) sets the interval, `10` minutes by default, and `0` turns the saves off for the match. When the match starts, the host turns the minutes into a number of frames at the match's game speed and sends that number to every player. Each machine then saves on the same frames, whatever its own setting, and a change of the setting during the match does not move them. A match a client launched uses the interval of its [launch file](/formats/spawn-ini/#automatic-saves) in the same way.

Each machine writes a [numbered save](#numbered-multiplayer-saves) without the saving box a player's save shows. The list describes it as `Auto-Save`, the time played, the map and the players, such as `Auto-Save 20:00 - Dune Patrol - Ann, Bob`. A player's save starts with `Multiplayer Game` instead.

A match started from the lobby or a room offers its five newest timed saves. A sixth stays in the folder for a machine that is a few frames behind, and the save after that replaces the oldest. Saves the players make are kept until the next match.

Spectators save like everyone else. After a player leaves, the others go on saving.

## What a save is called

The descriptions of automatic and quick saves, and the name the Save dialog suggests, name the game being saved. A skirmish goes by the name its map was chosen under, or `Skirmish` when the launch file gives none. A campaign mission of the stock game goes by its side and number and then its name, such as `Allied 1 - Operation: Time Lapse`; a Red Alert 2 mission's starts with `Red Alert 2`. Any other game, including a mod's own missions, goes by the scenario's description.

## Quick saves

The [`QuickSave`](/commands/quicksave/) command saves a campaign to `QUICKSAVE.SAV` and a skirmish to `QUICKSAVE_SKIRMISH.SAV`. Each replaces the previous quick save of its kind, so a skirmish quick save never replaces a campaign one. The file is written at the end of the frame in which the key was pressed, behind the saving box a menu save shows. The message list then shows `Game saved.` or `The game could not be saved.`

A quick save is described as `Quick Save: ` followed by the [game's name](#what-a-save-is-called), and the load dialog lists it like any other save. Like any completed save, it starts the automatic-save interval over.

[`QuickLoad`](/commands/quickload/) loads the quick save of the kind of game being played. The pages of the two commands list when each one is ignored. The default keys are Ctrl+F5 for the quick save and Ctrl+F9 for the quick load, in both control schemes.

## Objective saves

A campaign mission saves itself when the player completes an objective. [`AutoSaveObjectives=no`](/keys/autosaveobjectives/) turns these saves off. They are written to `OBJECTIVE1.SAV` through `OBJECTIVE10.SAV`: first the numbers that have no file, then the oldest file. They never replace a quick save or an automatic save. The message list shows `Game saved.` when the file is on disk. Like any completed save, an objective save starts the automatic-save interval over.

The save is made at the end of the frame in which the objective is completed. While a scene locks the player's input, it waits until the input is free, and objectives completed during the wait share one save, named after the last. No save is made once the mission is won or lost, or for an objective whose triggers win the mission within a minute. A win that waits for a unit's move is not foreseen, so the objective before it is still saved.

A mission has no list of objectives, so the game reads its triggers. An objective is complete when a trigger speaks an [announcer line marked `ObjectiveComplete`](/formats/eva-ini/) or shows a message that starts like `Objective 2 Complete`. A mission may instead give the next objective without such a report. The earlier objective then counts as complete if its repeated message was switched off. In a mission that never reports an objective, one minute since it was given is enough, unless its message is still due.

The save is named after the mission's side and number, or the mission's name when it has none, and the objective, such as `Soviet 1 - Capture 4 Power Plants to Power Time Machine`. The wording is that of the message that gave the objective, such as `Objective 3: Capture 4 Power Plants to Power Time Machine.` The game picks the objective by the number in the report, then by the repeated message that was switched off last, then takes the one given last. A long text is cut at a word. Without a text the save is called `Objective 2 complete`, or `Objective complete` when the count is not known because the game was loaded.

Messages are recognised in English only. In another language the announcer lines still make the saves, but the names have no wording.

## Saves of a total conversion

A total conversion such as Mental Omega has quick saves, automatic saves and objective saves of its own. Their names end in an underscore and the name of its mod folder, such as `QUICKSAVE_MentalOmega.SAV`, `AUTOSAVE1_MentalOmega.SAV` and `OBJECTIVE1_MentalOmega.SAV`. Yuri's Revenge uses the names without an ending, with or without other mods, and so does a client-launched game.

Beta 37 and earlier used the plain names for every mod. When the program starts from the menu, it renames such a file to the new name if the save records an installed total conversion and no file has the new name yet.

## Numbered multiplayer saves

A game against other machines writes every save, timed or from the options menu, as `SVGM_nnn.NET`. The number `nnn` is the lowest from `000` that no save of the match uses, so a match's saves count up in step on every machine. When every number up to `999` is taken, `SVGM_999.NET` is overwritten. A match that keeps a [limited number of timed saves](#timed-saves-against-other-machines) uses their numbers again.

Starting a new match deletes the numbered saves and the `spawnSG.ini` a previous match left. A resumed match keeps its files and continues the numbering.

A client-launched match copies its launch file into the folder as `spawnSG.ini` at its first successful save. The CnCNet client reads that copy to resume the match. If the copy cannot be written, the next save tries again.

The game no longer writes `SAVEGAME.NET`. Clients used to wait for a save under that name, rename it, and do the cleanup and copy themselves.

## Loading during a match

In a game against other machines, the master can load one of the match's saves while the match is running, from the options menu or from the [out-of-sync dialog](/systems/out-of-sync-recovery/). The list shows the match's own saves, written by this version in the same kind of network game. Only the 32 most recently written `.NET` files in the folder are read for the list.

A save is listed only once every player still in the match has reported the same checksum for the state it holds, or for a later one. When the match goes out of sync, or a save is loaded, each machine deletes the saves that were never confirmed in this way, since the games may already have differed when they were made.

Picking a save starts a five-second countdown on every machine. The request names the save by its frame and checksum, and each machine loads its own file of that save from its `Saved Games` folder:

1. It discards the commands still in transit for the running match and restores the save.
2. It gives each seated player the saved house with that player's name.
3. It reconnects to the other machines and compares its restored game with theirs, as a resumed save does. If the games differ, the match stops with a mismatch message.

A player who has left since the save was written has their house played by the computer.

No save is written while a load is pending. A machine that cannot load the save shows the loading error and leaves the match.

## What the file holds

The listing table holds the description shown in the list, the player's house, the campaign and scenario numbers, and the game type. It also holds three timestamps, all set to the time of the save, a game-version field that is always 1, the program name `SUN.EXE`, and the engine version stamp and save revision described in [What is checked](#what-is-checked). The header holds the version of the file format itself. The load dialog lists saves newest first by the file's last-modified time, not by these timestamps.

The game state is a fixed sequence of records, written and read in the same order. It opens with the scenario, the environment, the rules, the animation types and the map. The global values and the lists of the other type definitions and runtime objects follow, and outside a campaign the game options come last. Each list stores its length ahead of its members, and each member stores its fields one by one, so the file does not depend on how objects are laid out in memory.

The campaign is also recorded by name, so a mission pack installed or removed between the save and the load does not change which campaign the mission belongs to. If the campaign's pack is not installed when the save is loaded, the mission can be played, but it belongs to no campaign and a win is not recorded under the pack.

The listing table also holds the armor types that the rules and the scenario declare in `[ArmorTypes]`. A save from before Beta 38 does not have them, and a load reads them from the rules files and the scenario file instead.

The type definitions are stored in the save. A loaded game therefore uses the rules types it was saved with, not those in the current rules files. Artwork is not stored: once a type is restored, its shapes and voxel models are loaded again from the game's files, so a save loaded against changed files shows the current artwork.

The global values include the looping sounds that [Play Sound Effect At](/mapping/actions/taction-play-sound-at/) left at waypoints, each stored as the sound and its location. The sound that was playing is not stored. It starts again once its location is within hearing range after the load.

When [`CarryScenarioFile`](/formats/opents-ini/#what-a-save-carries) in `OPENTS.INI` asks for it, the scenario record also holds the scenario file itself, name and contents. The record has room for the file either way and is left empty when the file is not included. A [restart or replay](/systems/campaign-progression/#losing-and-restarting) after a load reads this copy, not the file on disk, which a client resuming the save may have replaced. A random map has no file to include.

## What is checked

A save is offered and loaded only when its version stamp matches the running version of OpenYR. The load dialog reads the header and listing table of every `.SAV` file in the `Saved Games` folder and skips any file stamped by another version, including another release. Tiberian Sun and earlier OpenTS releases wrote saves in a compound-document layout, which this format does not recognize, so those files are skipped as well. There is no conversion.

A save is loaded only when the running build also reads its save revision. Builds of one version share its stamp, and the revision tells apart those that store the game state differently. A build reads its own revision, and the build of revision 191 reads 190 and 189 as well, so a save made before the Computer AI option or before the kill counts covered every house still loads. A save with the running version's stamp but a revision the build does not read stays in the load list, dimmed, with `(Incompatible)` before its description. So does a save with no revision, written by a build from before saves recorded one. Trying to load it shows `This save was made by a build that stores games differently, so it cannot be loaded.`, and the list stays open. The delete list marks it the same way without dimming it, and the save list shows it like any other save, so saving over it replaces it with one the running build loads.

A save loaded without the dialog, such as a [quick save](#quick-saves), a network save or one resumed from a [launch file](/formats/spawn-ini/), is refused in the same way when its stamp differs or its revision is not read.

Apart from the version stamp, the save revision and the add-on the saved scenario requires, a save is not compared with the game loading it. A save made under one set of rules and loaded under another is not detected. The type definitions stored in the file replace the ones the current rules built.

The whole file, checksums included, is read and checked before the game in progress is cleared. A file that is truncated, damaged, written in a later format version, or of a save revision the build does not read is therefore refused before anything is replaced. Restoring then clears the game in progress and stops at the first record it cannot restore, or when the add-on the saved scenario requires is not installed. A load that stops there fails, and the game in progress is already gone.
