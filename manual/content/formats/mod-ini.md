---
format_id: mod-ini
title: mod.ini
summary: Names a mod, the overlay files it reads over the rules, art and AI files, and the base files and archives it replaces.
kind: file
source_files:
  - code/mods.cpp
  - code/mods.h
  - code/hudmod.cpp
  - code/deploymentconfig.cpp
  - code/init.cpp
  - code/gamefont.cpp
  - code/ui/uitheme.cpp
  - code/rules.cpp
  - code/rulesreload.cpp
  - code/rulescheck.cpp
filenames:
  - mod.ini
related:
  - type: using
    id: mods
  - type: format
    id: opents-ini
  - type: format
    id: ini-syntax
  - type: command
    id: ReloadRules
  - type: command
    id: launch:mod
---

`mod.ini` describes a [mod](/using/mods/) and sits in the mod's folder. The file is optional: a mod without it has no overlays, replaces no base files and takes its folder's name. The game reads `mod.ini` from the mod's folder only, never from an archive or another folder.

```ini title="mod.ini"
[Mod]
Name=High Tech
Description=Adds a laser tank and makes the Grizzly cheaper.
Rules=rules.ini
Art=art.ini
AI=ai.ini
```

| Key | Meaning |
| --- | --- |
| `Name` | The name the debug log and the [Mods screen](/using/mods/#the-mods-screen) give the mod. Without it, the name of the mod's folder. |
| `Description` | A description of the mod, which the Mods screen shows for the selected mod. |
| `Version` | The mod's version, which the title screen shows after its name. Without it, the title screen shows the name alone. |
| `Rules` | The rules overlay |
| `Art` | The art overlay |
| `AI` | The AI overlay |
| `Hud` | The HUD layout file, which moves and restyles the in-game interface's elements when `HudFramework=yes` |
| `Type` | What the mod is for: `total` for a total conversion, `submod` for a change to one, `missions` for a mission pack. Any other word, or no `Type`, is an ordinary mod. The word is read whatever its case. |
| `For` | For a `submod` or `missions` mod, the folder name of the mod it goes on, such as `MentalOmega`. A mission pack with no `For` goes on Yuri's Revenge; a submod with no `For` is an ordinary mod. A `For` that names the mod itself is dropped, and one that names a mod that is not a total conversion makes the mod an ordinary one. |

A mod without a `Type` takes its kind from the mod list the game ships, by folder name, so a mod installed before `Type` existed still sorts correctly. The [Mods screen](/using/mods/#the-mods-screen) uses the kind; the game itself reads the mods in the order `Mods=` gives, whatever their kind.

Each overlay key names a file relative to the mod's folder, such as `rules.ini` or `INI\rules.ini`. The game opens the overlay at that path only. If no file is there, the debug log says so and the game reads nothing in its place: a file of the same name in another folder or in an archive is never read instead.

`Hud` names a file of the in-game interface's layout, read only when `HudFramework` is `yes`; it is not read over a base file. The file's keys are described in the game's `docs/INGAME_UI.md`, under "Restyling the HUD from a mod".

## Replacing base files and archives

A mod that is a complete conversion, rather than a set of changes, can name its own copies of the files the game reads and the archives it mounts. `[Files]` and `[Palettes]` use the key names of the same sections in [`OPENTS.INI`](/formats/opents-ini/#the-files-it-reads), and `[Archives]` adds the archive prefixes.

```ini title="mod.ini"
[Files]
Rules=RULESCV.INI
Art=ARTCV.INI
AI=AICV.INI
Sound=SOUNDCV.INI
Theme=THEMECV.INI
Eva=EVACV.INI
Battle=BATTLECV.INI

[Archives]
ExpandPrefix=EXPANDCV,EXPANDMD
CachePrefix=ECACHE
```

| Key | Meaning |
| --- | --- |
| `[Files]` `Rules`, `Art`, `RA2Art`, `AI`, `Sound`, `Theme`, `Eva`, `Battle`, `LanguageRules`, `MultiplayerRules`, `Tutorial`, `UI`, `Keyboard`, `Mission`, `MapSelect`, and the `Expansion` keys | The name of the file the game reads in place of the deployment's. The game looks for it in the usual [search order](/formats/opents-ini/#the-order-files-are-searched-for-in), so the file may sit in the mod's folder or in one of its archives. |
| `[Files]` `TheaterSuffix` | The suffix of each theater's tile set file. `MO` reads `TEMPERATMO.INI` in place of `TEMPERATMD.INI`, and a theater without such a file falls back to its `MD` file. |
| `[Palettes]` `Scheme`, `Game` | The palettes in force until a theater is loaded |
| `[Archives]` `ExpandPrefix` | Comma separated prefixes of the numbered expansion archives. `EXPANDCV` mounts `EXPANDCV99.MIX` down to `EXPANDCV00.MIX`, and the archives of an earlier prefix are searched before those of a later one. The default is `EXPANDMD`. |
| `[Archives]` `CachePrefix` | The same for the cached archives. The default is `ECACHE`. |
| `[Archives]` `Theme` | A score archive mounted before `THEMEMD.MIX`, so the music it holds is found first. Mental Omega sets `THEMEMO.MIX`. The default is none. |

`[Menu]` `FollowMenuButtons=no` keeps every title menu button although the mod's UI file hides, disables or redirects some in its `[UISettings]` section. The default is `yes`: the menus follow the UI file. A mod written for a launcher that supplies its own menus often hides the Single Player and Skirmish buttons, and this key keeps them.

A key the mod leaves out keeps the value the deployment or an earlier mod gave, and where two mods write the same key the later mod's value is used. These keys replace a file's name, so they differ from `Rules=`, `Art=` and `AI=` under `[Mod]`, which name an overlay that is read over the base file. `Settings` cannot be set here: the player's settings file is read before any mod is installed.

While a mod is active, the game mounts the patch and expansion archives ahead of the language archives. `RA2MD.CSF`, and any other file the language archives hold, can then come from the mod's `EXPANDCV` archive. Without a mod the language archives stay first. A file the game reads into memory, such as a shape or a palette, is read from a mod's expansion archive on first use and kept until the game exits, so a mod's large expansion archives need not be cached.

## The Display section

`[Display]` `OriginalGameFont` forces the player's [Original game font](/keys/originalgamefont/) setting on or off for every player while the mod is active. `yes` reads the game's text font, `GAME.FNT`, from the base game's archives and passes over the mod's own; `no` uses the first `GAME.FNT` the game finds, which is the mod's when it ships one. The page of the player's setting then has no say, and the choice applies from the next start. A mod leaves the key out to let each player decide. A mod whose font has glyphs the original lacks, such as a translation, sets `no`, and where two mods write the key the later mod's value is used.

```ini title="mod.ini"
[Display]
OriginalGameFont=no
```

`[Display]` `GlyphFallback` forces the player's [Backup font](/keys/glyphfallback/) setting on or off for every player while the mod is active. `yes` draws a character the game font lacks from an installed system font; `no` draws it as a question mark. The page of the player's setting then has no say, and the choice applies from the next start. A mod leaves the key out to let each player decide. Where two mods write the key the later mod's value is used.

```ini title="mod.ini"
[Display]
GlyphFallback=yes
```

`[Display]` `SidebarOpacity` forces the player's [Sidebar opacity](/keys/sidebaropacity/) setting to a whole number of percent from 0 to 100 for every player while the mod is active: 100 draws the build panel and the command bar solid and 0 leaves their backgrounds clear. The slider on the Graphics page then shows the mod's value and has no say, and the value applies at once. A mod leaves the key out to let each player decide, and where two mods write the key the later mod's value is used.

```ini title="mod.ini"
[Display]
SidebarOpacity=100
```

## Menu tints

The modern menus take their colours from a faction tint, one of Allied blue, Soviet red and Yuri purple. `[Menu]` `Tints` adds more to the list the Menu theme setting offers and the Random choice draws from: a comma separated list of names, each described by its own `[MenuTint.<name>]` section. A name the game knows needs no section. The game knows `Epsilon` (amber) and `Foehn` (teal), so a mod for Mental Omega only lists them. A tint with no accent colour and no known name is left out, as is a name that a tint already has. Where two mods name the same tint, the later mod's keys win.

| Key | Meaning |
|---|---|
| `Name` | The label on the Menu theme list. The default is the tint's name. |
| `Accent` | The tint's colour, written `#rrggbb` or `red,green,blue` from 0 to 255. The game makes the panel fills, frames, buttons and text colours of the tint from its hue, by the recipe of the shipped tints, so the menus stay legible and keep every state apart by brightness and shape. |
| `Logo` | A picture, a file of the mod, that shows above the title menu's panel in place of the game's logo while the tint is in force. It is drawn at 400 by 128 dp, scaled to fit, so a picture of that shape fills it. |

```ini title="mod.ini"
[Menu]
Tints=Epsilon,Foehn,Scarlet

[MenuTint.Scarlet]
Name=Scarlet Dawn
Accent=#d0305a
Logo=scarlet-logo.png
```

The tints a mod adds never change what the game shows without that mod: the three shipped tints keep their own colour sheets, and a mod that wants to recolour one of them replaces its `tint-<name>.rcss` file in the way [UI files](/systems/ui-files/) describes.

## Menu themes

A mod gives the modern menus its own look with a `[MenuTheme]` section. The theme sits over the modern layout and keeps the cut-corner frames; it replaces a frame only where the mod gives button or panel art. The menus scale with the window as before, and the Classic menu style ignores the theme. Every key is optional. A file that is missing, or a picture that is not a PNG, is left out with a line in the log, and that part of the menus keeps the default look. Where two mods have a theme, the later mod's theme is used.

| Key | Meaning |
|---|---|
| `Name` | The theme's name in the log. The default is the mod's folder name. |
| `Force` | `no` turns the theme off, so the menus keep the faction tint of the Menu theme setting. Without it, or with `yes`, the theme shows. |
| `Accent` | The colour the buttons, frames and selections are made from, written `#rrggbb` or `red,green,blue`. The game keeps its hue and makes the rest by the recipe of a [menu tint](#menu-tints). The theme's colours replace the player's Menu theme tint while it is in force. |
| `Text` | The colour of captions, headings and labels. |
| `AltText` | The colour of the text on controls: buttons, lists and drop-downs. |
| `Panel` | The fill of the panels, lists and pop-ups. The game makes the darker fills of fields and the shade over the background from it. |
| `Disabled` | The text colour of a disabled control. A disabled control stays flat and dim, so it never relies on this colour alone. |
| `ClientIni` | A CnCNet client's colours file, such as `Resources\DTACnCNetClient.ini`, a path in the mod folder. Its `[General]` keys `UILabelColor`, `AltUIColor`, `AltUIBackgroundColor` and `DisabledButtonColor` give `Text`, `AltText`, `Panel` and `Disabled`, and its `MainMenuTheme` gives `MenuMusic`, unless the section gives them itself. The file is read when the game starts; if it is missing, those colours keep the default. |
| `Logo` | A picture that shows above the main menu's panel in place of the game's logo. Only the part of the picture that is not transparent is drawn, with its proportions kept. The Classic menu style has no such panel and ignores the theme; where a mod's title picture has no art, it shows the logo, scaled to fit, in the title art's place, or else the mod's name. |
| `LogoAlign` | `left`, `center` (the default) or `right`: which edge of the panel the logo lines up with. |
| `LogoOffset` | `x,y` in dp that moves the logo from there, up to 400 either way. Default `0,0`. |
| `LogoScale` | The logo's width as a percent of the panel's width, from 20 to 130. Default 120. |
| `LogoGap` | The space in dp between the logo and the panel, from 0 to 200. Default 16. |
| `MenuMusic` | The name of a theme in the mods' theme files (for example `ChaoticImpulse`) that plays in the menus in place of the game's menu theme. A name no theme has leaves the game's own. `ClientIni` gives it from `MainMenuTheme` when the section does not. |
| `Background` | A picture behind every menu, scaled to cover the window, in place of the menu battle and the game's art. |
| `MenuArt` | A picture behind the title menu, in place of `Background`. |
| `ButtonArt`, `ButtonHoverArt` | A button picture and the one under the pointer or while pressed, stretched as a nine-slice and drawn a little translucent, so the dark frame behind still shows. Without `ButtonHoverArt` the button picture is used for both. |
| `ButtonSlice` | How many pixels at each edge of the button picture stay unstretched, 1 to 64. The default is 4. |
| `PanelArt`, `PanelSlice` | The same for the panels, with a default slice of 8. |
| `ClickSound`, `HoverSound` | A sound played when a control is clicked, and when the pointer reaches a button. |
| `Font` | A TrueType font for the menus. |

Name each picture, sound and font by its file name; the file lies at the top of the mod's folder, as a tint's `Logo` does. Pictures are PNG. Mod art stays with the mod: the game ships none of it.

```ini title="mod.ini"
[MenuTheme]
Name=Scarlet Dawn
Accent=#d0305a
ClientIni=Resources\DTACnCNetClient.ini
Background=scarlet-bg.png
ButtonArt=scarlet-button.png
ButtonHoverArt=scarlet-button-hover.png
```

The Classic menu style never shows a theme.

## How overlays are read

An overlay is read into the same database as the file it changes. A key it writes replaces the earlier value, a section or key it adds is added, and everything else keeps its earlier value. [INI syntax](/formats/ini-syntax/#repeats-and-later-files) covers how a replaced key moves within its section, which matters for type lists.

| Overlay | Read over | Read |
| --- | --- | --- |
| Rules | The rules file | At startup, and again by [Reload rules](/commands/reloadrules/) |
| Art | The art file, and the expansion's art file when Firestorm is enabled | At startup, when a game starts or a saved game loads, and by Reload rules |
| AI | The AI file | At startup |

The mods' overlays of one kind are read in mod order, so where two mods write the same key, the later mod's value is used.

The rules overlays sit directly above the rules file. Every rules layer the game reads later still overrides them: the translated rules, the expansion's rules when Firestorm is enabled, the [multiplayer rules](/formats/multiplayer-rules/) outside a campaign, and the map's own rule overrides.

A type that a rules overlay adds to a type list, such as `[InfantryTypes]`, is created when a game starts, like a type the rules file lists.

## Checking overlays

At startup and after each Reload rules, the game checks each mod's rules and art overlays for keys the engine does not read and values it cannot parse, and writes each finding to the debug log as an `INI check:` line under the overlay's path. The check runs beside the game, so its lines can follow others in the log, and only when `inicheck-catalog.tsv` is beside the executable, where every release has it. A type section in a rules overlay is checked when the rules file, an earlier mod's rules overlay or the overlay itself lists the type.

## Loading screen sides

On a screen wider than 4:3 the [loading screen](/systems/loading-screens/#a-wide-screen) fills the bars beside its 4:3 layout with a blurred, darkened copy of its own picture in the modern menu style. `[LoadScreen]` changes that for the mod.

```ini title="mod.ini"
[LoadScreen]
SideFill=no
```

| Key | Meaning |
| --- | --- |
| `SideFill` | `no` leaves the bars black, as the classic menu style does. Without the key, or with `yes`, the modern style fills them. A mod's own widescreen picture is drawn whatever this key says. |
| `SideFillBlur` | How far the blur spreads, as a percent of the picture's width, from 1 to 25. Without the key, 7. |
| `SideFillBrightness` | How bright the filled bars are, as a percent of the picture's own brightness, from 0 to 100. Without the key, 50. |
| `HiResPictures` | `no` stops the loading screen looking for [converted high-resolution copies](/systems/loading-screens/#high-resolution-pictures) of its picture. Without the key, or with `yes`, it looks. |
| `NativeBars` | `no` keeps the original title bar, progress strip and player bars under the modern style, which otherwise draws them, with the loading message and the player names in the game font, at the screen's own resolution. |
| `NativeFlags` | `no` enlarges the country flag pictures with the rest of the layout under the modern style, which otherwise enlarges each flag picture on its own by a whole number, every pixel a sharp square. The mod's own flag pictures are used either way. |

## Mission list

A mod played through a CnCNet client can give the mission browser the client's own mission list, which orders and groups the missions as the client does. The list is the client's `INI\Battle.ini`, or `INI\BattleClient.ini` as Mental Omega names it. The game finds either file in the mod's folder without a key, or reads the file `[Missions]` names.

```ini title="mod.ini"
[Missions]
List=INI\BattleClient.ini
```

| Key | Meaning |
| --- | --- |
| `List` | The mission list file, relative to the mod's folder. `no` turns the list off for this mod. Without the key the game uses `INI\BattleClient.ini` or `INI\Battle.ini` from the folder when one is there. |
| `Progress` | `no` turns off the count of won missions in the group headers of the mission list. Without the key, or with `yes`, the counts show. |
| `YurisRevenge` | `yes` lists the [Yuri's Revenge missions](/systems/campaign-progression/#yuris-revenge-missions) after the first of each side and `no` leaves them out. Without the key they are listed while the game reads Yuri's Revenge's own `RULESMD.INI` and `BATTLEMD.INI` and no active mod is a total conversion or has a mission list or grouping of its own. |
| `RedAlert2` | `yes` lists the [Red Alert 2 missions](/systems/campaign-progression/#red-alert-2-missions) and `no` leaves them out. Without the key they are listed while the game reads Yuri's Revenge's own `RULESMD.INI` and `BATTLEMD.INI` and no active mod is a total conversion. |
| `RedAlert2Rules` | `yes` gives a Red Alert 2 mission the changes in `ui/ra2rules.ini` and `no` plays it on the rules as they are. Without the key it gets them while the game reads Yuri's Revenge's own `RULESMD.INI`. |

The browser reads the list's `[Battles]` section in order, as the client does. A value that names a section without `Scenario=` is a group heading, and its `Description=` is the group's title, with the dashes around it dropped; a heading with a blank description only spaces the client's list and is not shown. Any other section is a mission. Its `Scenario=` names the map of a campaign the game offers, `Description=` is its name in the list, `LongDescription=` is its briefing text with each `@` a line break, and `Enabled=no` shows it greyed out so it cannot start. A value that names no section is passed over, and so is a mission whose map is no campaign of the game.

The listed missions come first, in the list's groups and order. Missions the list does not name keep their usual groups after them. A campaign with no `Description=` in its battle file is named by its map's `Name=` under `[Basic]`; when that map also has `EndOfGame=yes` it is an epilogue, which comes after the missions under *Epilogues*. When several mods have a list, the last one is used; a mission pack's list is not one of them, see [Mission packs](#mission-packs). A game in which no mod has a list keeps the browser's own groups. The game logs the file it read and the missions it could not place on a `Mission browser:` line.

A long description is one text with paragraphs. The client's `@` is a line break; a run of them makes one blank line, which the browser shows as a gap between paragraphs. The client's file was also wrapped by hand, so an `@` inside a sentence (the next word starts in lower case) is read as a space. A mod whose descriptions use `@` that way for real breaks turns the joining off with `JoinWrappedLines=no` in `[Missions]`. A client file in the Windows code page (a curly apostrophe is the byte 0x92) is read as such, so every character from 0x80 to 0x9F shows as itself.

### Mission packs

A mod with `Type=missions` is a mission pack. The mission browser has a switch on the line of its *Missions* caption, *Campaign* and *Custom*. *Campaign* lists the missions of the game, as it does with no pack on. *Custom* lists the missions of every installed pack for the running game. Each pack's missions stand under headings that carry the pack's name: "Pack name: Heading", or the pack's name alone when its list has one heading or none. Each side keeps its own selected mission while the screen is open, and the screen opens on the side that holds the mission chosen last. With no pack installed, *Custom* reads "No mission packs" and Start is off; **Add pack** [installs one from its zip](/using/mods/#mission-packs). The switch is pressed with the mouse, with Left and Right on one of its parts, or with Ctrl and Left or Right anywhere on the screen.

The campaigns of a pack come from its own battle file, opened from the pack's folder: the file `[Files]` `Battle=` names, or else the pack's mission list when that has a `[Battles]` section, as the client's `INI\Battle.ini` does. Its `Scenario=` names the map. A mission whose map is the game's own, unchanged, and which the game lists itself is not listed for the pack, since the list of a pack made for the original launcher repeats the game's missions. The mission list and the grouping come from the pack's own `[Missions]`, as above. Another mod's `Battle=` is not replaced by the pack's.

Every pack in a `Mods` folder whose `For` names an active mod is listed without being in [`Mods=`](/keys/mods/), and so is a pack without a `For` while no total conversion is on. A pack that `Mods=` or `-MOD=` names is listed whatever its `For` says.

#### What a pack changes

A pack's files count only in the pack's own missions. When one of them starts, restarts, goes on to its next map or is loaded from a save, the game reads the pack's rules, art, AI, sounds, music, string tables and archives over those of the game, in the place of a mod that is last in the list: its `Rules`, `Art` and `AI` overlays and its `[Files]`, `[Palettes]` and `[Archives]` keys work as they do for any mod. Back at the main menu, and when a mission of the game or of another pack starts, the game reads its own files again. A skirmish and a multiplayer game never have a pack's files, so players with different packs can play together. The change takes one to two seconds for a large pack and needs no restart.

Two packs may therefore change the same rules, and may use the same map file names, section names and archive names. The record of won missions keeps a pack's win under the pack's folder name before the map, as `PackName/MISSION01.MAP`. A save names its pack and loads whichever other packs are installed.

A pack installed without a `mod.ini` gets one with its `Name`, `Type=missions` and `For`, and an `INI\Battle.ini` when it has no list.

These parts of a pack are not used: a [menu theme](#menu-themes) and fonts of the interface.

### Grouping the missions

A mod can group its missions itself, in a small file of its own, when it has no client list or the list does not cover them. The file is `INI\MissionGroups.ini` in the mod's folder, or the one `[Missions]` names.

```ini title="mod.ini"
[Missions]
Groups=INI\MissionGroups.ini
```

```ini title="INI\MissionGroups.ini"
[Groups]
1=Allied — Act 1
2=Allied — Act 2

[Missions]
AREDDAWN.MAP=1
ASIREN.MAP=2

[Epilogues]
ALLEND.MAP=| Allied Epilogue
FINALE.MAP=END.BIK | The End
```

| Key | Meaning |
| --- | --- |
| `Groups` (in `mod.ini`) | The grouping file, relative to the mod's folder. `no` turns it off for this mod. Without the key the game uses `INI\MissionGroups.ini` when the folder has one. |
| `JoinWrappedLines` (in `mod.ini`) | Whether the long descriptions of the mission list join a wrapped line, as above. On by default. |
| `[Groups]` | The group headings, numbered. The numbers are only names for `[Missions]`; the headings show in the order of their keys. |
| `[Missions]` | A map file, then the number of its heading. The missions of a heading keep the order of the keys. A map that no campaign starts, or a number no heading has, is passed over. |
| `[Epilogues]` | A map file that is an epilogue, not a mission, then the movie that shows it and, after a `\|`, the name the Movies list gives it. No campaign list offers the map as a mission. The Movies list shows it in an Epilogues section: with a movie, picking it plays that video (when the game finds the file); with nothing before the `\|`, picking it plays the map as a cinematic, which the player only watches. Both the movie and the title are optional. |

A cinematic loads like a mission, without the briefing, and runs with no sidebar, radar or command bar and no input: nothing can be selected or ordered. Esc or a click ends it, as does the map's own win or lose action, and the game returns to the Movies menu. It shows no win, lose or score screen and writes no campaign progress, autosave or replay. Epilogue maps with no `\|` title are named by their file name.

The headings of the client's mission list come first, then the grouping's headings, then the missions that neither names in their usual groups. The mission list wins over the grouping for a mission both name. Stock Yuri's Revenge and Red Alert 2 have no such file, so their groups do not change. Mental Omega's file groups the missions by faction and act from the `SideName=` and `Act=` keys of its client list; `scripts/make_mission_groups.py` writes it.


## Game modes and game options

A mod can give the skirmish lobby its own game modes and game options, declared in the files of the CnCNet client the mod is played through. `[Lobby]` names those files, relative to the mod's folder, and the paths inside them are taken from the same folder.

```ini title="mod.ini"
[Lobby]
Maps=INI\MentalOmegaMaps.ini
Options=Resources\GameOptions.ini
CustomMapModes=Standard,No Bases
```

| Key | Meaning |
| --- | --- |
| `Maps` | The client's map list file: its `[GameModes]`, one section per mode, `[MultiMaps]` and one section per map. A map's file may lie in the folder the list gives, such as `MapsMO\Standard`, or at the top of the mod's folder, which is searched first |
| `Options` | The client's game options file, whose `[SkirmishLobby]` lists the check boxes and drop-downs the skirmish lobby shows, and whose `[MultiplayerGameLobby]` lists those of the CnCNet room. Its `[RandomSelectors]` section names choices such as `Any Soviets=3,4,5` that every lobby adds to its country lists: each stands for the listed countries, counted from 0 in the list's order. The skirmish lobby picks one at random when the match starts; the LAN lobby and the room pick one when the player chooses the name. Its `[MPColors]` section (`Name=red,green,blue,index`) names the colors the lobbies offer, eight to sixteen of them |
| `CustomMapModes` | The modes that also offer maps the map list does not name, such as the game's own maps. Without it, such maps are offered in no mode. |
| `LegacyMapCode` | `yes` (the default) lets a mode whose own map code file is missing use the file its section's `CustomIniPath` names, when the `INI/Map Code` folder holds it. `no` leaves such a mode unavailable. |
| `CoopEnemiesAllied` | `yes` (the default) puts the computer seats a co-op or challenge map fixes on one team, allied with each other. `no` leaves each of them on its own. |
| `CoopMinPlayers` | `yes` (the default) stops the host of a LAN game from starting a co-op map with fewer people than the `MinPlayers` of its section in the map list. `no` lets one person start it. |
| `TidyMapNames` | `yes` (the default) passes over a map name that is a placeholder (`No Name`, `<none>`), gives the words of a name written in one case, or made from a file name, capitals, and lists the maps by those names. `no` shows the names as the map list and the maps give them. |
| `Sounds` | `yes` or `no` forces the sounds of the player's [Lobby alerts](/keys/lobbyalerts/) setting on or off for every player while the mod is active; the flashing taskbar button still follows the player's choice. Leave it out to let each player decide. |
| `MapFavorites` | `no` hides the stars and the Favourites and Recent lists in the map picker and stops remembering played maps. Without the key, or with `yes`, they are on. |
| `Presets` | `no` hides the preset bar of the skirmish lobby. Without the key, or with `yes`, it is shown. |
| `Spectators` | `no` stops people joining a LAN game or CnCNet room to watch, and removes Spectator from their side lists; `yes` keeps it on. Leave it out to let each host decide with the `/spectators on` and `/spectators off` chat commands. The skirmish screen is not affected. |
| `LateSpectatorDelay` | How many seconds a late spectator of a LAN game or CnCNet match sees the match behind the players, from 0 to 3600. The default is `180`. The host switches late spectators on in the room; see [Observers](/systems/observers/#watching-a-running-match). |
| `SoundJoin`, `SoundLeave`, `SoundMessage`, `SoundStart` | The sound the lobby plays when a player joins, a player leaves, a chat message from someone else arrives, and the game is about to start. Each is a sound name from `sound.ini`, or `none` for silence. Without them the lobby plays the game's `PlayerJoined`, `PlayerLeft`, `IncomingMessage` and `GameForming` sounds. |

The skirmish lobby and the room of the built-in CnCNet lobby then show a game mode list and the declared options in place of their own switches and sliders, and list only the maps the chosen mode offers. In a room the host chooses and every other player sees the choice, and a player whose files differ from the host's cannot get ready. When several mods name `Maps`, the last one is used. A game in which no mod names `Maps` keeps the lobby as it was. How the game reads the declarations and applies them to a match is described in `docs/LOBBY_MODES.md` in the source tree.
