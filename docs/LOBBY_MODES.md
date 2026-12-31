# Lobby game modes and game options

A mod can give our skirmish lobby and the room of our built-in CnCNet lobby its own game modes and game options. We
read them from the files of the CnCNet client the mod is played through, so a mod such as Mental Omega needs no files
written for us. When no mod declares any, the lobbies offer the game's own modes and keep their stock switches and
sliders ([The stock modes](#the-stock-modes)).

## The files

`mod.ini` names the client's two files under `[Lobby]` (see the manual's `mod.ini` page):

| File | What we read |
| --- | --- |
| `Maps=`, the map list (`MentalOmegaMaps.ini`) | `[GameModes]`: the mode names, in order. One section per mode: `UIName`, `MapCodeIniName` (or `MapCodeININame`), `ForcedOptions`, `ForcedSpawnIniOptions`, `MultiplayerOnly`, `HumanPlayersOnly`. `[MultiMaps]` and one section per map: `Description`, `GameModes`, `ForcedOptions`, `ForcedSpawnIniOptions`, `Credits`, `UnitCount`, `Bases`. |
| `Options=`, the game options (`GameOptions.ini`) | `[SkirmishLobby]` (the skirmish lobby) or `[MultiplayerGameLobby]` (the CnCNet room) `CheckBoxes` and `DropDowns`, one section per control, `[ForcedSpawnIniOptions]`, `[RandomSelectors]` and `[MPColors]`. A check box: `Text`, `ToolTip`, `Checked`, `SpawnIniOption`, `CustomIniPath`, `Reversed`, `EnabledSpawnIniValue`, `DisabledSpawnIniValue`, `Visible`. A drop-down: `OptionName`, `ToolTip`, `Items`, `ItemLabels`, `DefaultIndex`, `DataWriteMode`, `SpawnIniOption`, `Visible`. |

Every path in the files, such as `INI\Game Options\Stolen Tech.ini`, is taken from the mod's folder. A map is opened by its file name alone, so the folders `[MultiMaps]` names are added to the file search when the mod starts, after the top of the mod's folder.
`scripts/setup_mo_mod.ps1` copies Mental Omega's files into the mod folder in their own folders and writes the
`[Lobby]` section, with `CustomMapModes=` taken from the client's `AllowedCustomGameModes`. A mod folder that has the
files but no `[Lobby]` section has no modes in either lobby, so a mod folder made by hand needs the section too.

A mode name, an option's text or an item's label in a script other than Latin, Greek or Cyrillic, such as the Chinese
ones Mental Omega's own client ships, is not shown, and a tip in such a script is left out. For a name, a text or a label
we show the declaration's English name in its place: the mode's section name, the option's name read as words (`chkShortGame`
gives Short Game), and the item's file name read as words. The debug log lists the overlay files the declarations
name that the mod's folder lacks (`[Lobby] ... which ... lacks`) and how many there are.

## How a choice becomes a match

We follow the open-source CnCNet client (xna-cncnet-client): `GameMode.cs`, `GameLobbyBase.cs`,
`GameSessionCheckBox.cs`, `GameSessionDropDown.cs`, `MapCodeHelper.cs` and `Map.cs`, read for their behaviour only.

- The mode's overlay is `INI\Map Code\<MapCodeIniName>`, by default `INI\Map Code\<mode name>.ini`. The mode
  section's `CustomIniPath` is not read by the client, and we do not read it either.
- Forced options come from the section `ForcedOptions=` names: a number sets a drop-down's item, anything else a
  check box. The mode's apply first, then the map's (`ForcedOptions=` on a map lists several sections). A forced control
  shows its value and cannot be changed; the person's own value comes back when no mode or map forces it.
- Launch keys, in the client's order: each check box (`EnabledSpawnIniValue`, by default `True`, when checked,
  reversed by `Reversed=yes`), each drop-down (`Boolean` writes whether the item is past the first, `Index` its
  position, `String` the item, `MapCode` nothing), then `[ForcedSpawnIniOptions]`, the mode's
  `<mode>ForcedSpawnIniOptions` section (or the one its `ForcedSpawnIniOptions=` names), the map's forced keys and its
  `Credits`, `UnitCount` and `Bases`. A later key replaces an earlier one.
- Overlays, in the client's order, over the map: the mode's overlay, `INI\Map Code\GlobalCode.ini` when present,
  each check box's `CustomIniPath` when it is on (off when `Reversed`), then each `MapCode` drop-down's item. Each
  overlay is merged key by key; an empty value removes the map's entry. Its `[GameModeIncludes]` entry for the mode
  merges one more file. Its `ReplaceMap<Section>` sections (`Aircraft`, `Infantry`, `Units`, `Structures`, `Terrain`)
  swap the type of the map's objects of a type, or remove them when the value is empty.

Mental Omega's No Spawn Previews option empties the `[Header]` entries that place the starts, which removes them from the merged map; the loading screen then marks no start positions (the log has `[LoadScreen] The map shows no start positions.`). The client writes the merged map as `spawnmap.ini`. We merge into the scenario as the game reads it, before anything
in it is read, so the overlays' rules sections reach the rules as a map's own sections do.

The launch keys set the match options the way a launch file does: the menu's own switches and sliders are not used,
and an option no key sets takes the launch file default. `GameMode` picks the multiplayer mode, so Unholy Alliance and
Ultimate Alliance play the engine's Unholy mode. A key the game does not read, such as `StolenTech`, is written to the
debug log once a run and kept in the launch file the game writes.

## Persistence

The choice is the mode and the person's value for each option, as `Mode|option=value|...`. The lobby remembers it in
`[Skirmish] Lobby=` of the settings file, the session keeps it in `GameOptionsType::LobbyChoice`, a save stores it,
and `Spawner_Describe_Session` writes it as `[LobbyChoice]` with the launch keys in `[Settings]`, so a replay or a
restart applies the same overlays. The choice is part of the session identity only when a match has one.

## The skirmish screen

The lobby lists the declared modes under Game Mode, apart from `MultiplayerOnly` modes. Its Game Options window shows the
options as rows of the declared settings pattern (`code/ui/uisettingrows.*`, `ui/setting-rows.rml`) in place of the stock
ones: drop-downs under Match, switches under Rules.
A drop-down is the `CHOICE` row kind. A forced row is greyed and says "Set by <mode>" or "Set by the map" next to it,
and its tip says the same. A `[RandomSelectors]` entry (`Any Soviets=3,4,5`) adds a name to each row's country list after Random that stands for the listed countries, counted from 0 in the list's order. A match picks one of them for the row when it starts, away from the game's random numbers, and the lobby remembers the name. The room and the LAN lobby list the same selectors after the countries (after Spectator in the room and the LAN lobby). Choosing one there settles on one of its countries at once, away from the game's random numbers, so the other players see that country; the box keeps showing the selector while that country is the player's own. The map picker lists the maps the mode offers: those whose `GameModes` name it, and the maps
the list does not name when the mode is in `CustomMapModes`. Choosing a mode the shown map is not in moves the lobby
to the first map on hand that the mode offers.

The skirmish map preview carries a numbered pin on each start the map places (`#pins`, `code/ui/uimappins.*`). The pin lies
where the preview's own start mark does, from the map's `[Waypoints]` and `[Map]` `Size` and `LocalSize`. A free pin is a hollow
disc with the number; a seat's pin is a square in the seat's colour. Clicking a free pin gives the player's own seat that start.
The LAN room and the CnCNet room show the same pins over their preview. In the CnCNet room a pin is taken by the player whose start it is, in that player's colour, and a click on a free pin sets the player's own start through the room's start choice. The LAN room has the same choice: the host takes it, and refuses a start another player holds.

The skirmish lobby also offers presets: Presets saves the current setup under a typed name in `LobbyPresets.ini` of the user folder, in the layout of the remembered setup, and loads or deletes a saved one. A mod can turn the bar off with `Presets=no` in `[Lobby]` of its `mod.ini`.

## The CnCNet room

The room of the built-in CnCNet lobby shows the same declarations under the options file's `[MultiplayerGameLobby]`
section, whose game speed drop-down and the like differ from the skirmish's. Its host picks the mode from a drop-down
that lists every declared mode, `MultiplayerOnly` ones too, and sets the options as rows. A mode whose
`HumanPlayersOnly` is true takes the computer players away. The map picker lists the maps the mode offers, and choosing a mode
the shown map is not in moves the room to the first map on hand that the mode offers, as the skirmish lobby does. The
declared options replace the room's own switches and the speed, units, tech and credits sliders; Extra Seats and the
spectator options stay.
A guest sees the host's mode and the rows greyed with "Set by the host". A co-op or challenge map fixes the room's seats too
([Co-op and challenge seats](#co-op-and-challenge-seats)).

The room sends the choice with its other options as three keys: `LobbyMode`, the mode's name; `LobbyValues`, one
character per declared option in declared order, a base 36 digit for a value the host set and `.` for the rest; and
`LobbySig`, a number made from the mode names and the options' names and sizes. A guest whose files give another
number, or have no such mode, cannot get ready, and the start note says why. The room's stock switches and sliders are
left out of the options when a lobby is declared, which keeps the line under the 430 bytes the chat server passes on
whole. A line that is still too long is not sent, and the host is told in the room's chat.

When the host starts the match, each player writes the launch file the same way: the room's own values first, then the
launch keys the choice writes for the map, which replace the room's values of the same keys, and the choice as
`[LobbyChoice]`. The match then applies the mode's and the options' overlays when it reads the scenario, as a
skirmish does, so every copy reads the same map. A match copy that has a network game type reads the choice against
the `[MultiplayerGameLobby]` declarations; a skirmish reads it against `[SkirmishLobby]`.

## Maps in the CnCNet room

The room sends no map files, so a guest needs the host's map, the same file, to get ready. The map picker of a room lists no random map and has no
Create Random Map button, and a room that would open on the last random map opens on the first map of the list. A map that is neither in the game's archives nor
in the folder of an active mod (`Map_Is_Shipped`) is the host's own: the host can pick it, and a line above the chat says that only players
who have the same file can get ready. A guest who lacks the map, or has another file under its name, reads which of the two it is and to ask the host for another map.

The LAN transfer (`sendfile.cpp`) is not used here. It runs between the lobby's own sockets, while a room has only the chat channel until the match's
relay opens.

## Host controls and the ignore list in the CnCNet room

The room and the lobby have these controls beside the player list. Each is labelled in words, and none needs a new
protocol.

The host has Remove, Ban, Lock and Auto-start. All four act on the chat network's own commands, which the stock CnCNet
client uses too, so a stock client in the channel sees nothing it does not know.

| Control | What the host's copy does | On the wire |
| --- | --- | --- |
| Remove | Tells the guest why (`OYRREFUSE`), then removes it. On a computer player's row it takes that player out of the match. | `KICK` |
| Ban | Removes the guest, then refuses the nick for the rest of this room's session. A ban is never written to a file. | `MODE #room +b nick!*@*` before the `KICK`; a nick that gets in anyway is kicked again |
| Lock / Unlock | Nobody new gets in; the players in the room stay. The game list shows the padlock. | `MODE #room +i` and `-i`; the room's `GAME` listing carries the locked flag |
| Auto-start | Starts the match by itself the moment every guest is ready, as a press of Start does. | Nothing: it only changes when the host's own screen presses Start |

The XNA client's game lobby has the same four: Kick and Ban, Lock Game, and Auto Launch (since 3.0.1), as our research
of the client lists them. We have not read its source for these controls, so the wire commands above are the chat
network's standard ones and may differ from the XNA client's exact messages. Our room
protocol runs inside the room's `OYR*` messages, which the XNA client does not read, so a stock client cannot join a room
anyway. A guest cannot use any of the controls: the buttons are not shown to it, and the chat network accepts a ban, lock
or kick only from the room's operator, which is the host. A ban sets a mask on the nick only, because the room does not
learn a guest's host name; a banned player who changes nick gets in again, as with any nick ban.

The ignore list is each player's own. Ignore and Unignore are buttons beside the CnCNet lobby's user list and the room's
player list; they act on the players picked. An ignored nick's chat lines, actions, notices and whispers are dropped
before the lobby keeps them, in the lobby and in rooms, and lines already shown are removed. The nick stays in the user
list and the player list with the word "ignored" next to it. Room messages that run the game are not chat and still
arrive, so ignoring a host does not break the room.

The list is `CnCNetIgnore.ini` in the user folder: a `[Format]` `Version=1` entry and an `[Ignored]` section of numbered
nicks. It holds nicks only and is kept between sessions. A nick matches without regard to case, with the chat network's
folding of `[]\~` and `{}|^`.

The host's Start reads Force Start while guests are not ready and the start can be forced; it asks first and names them. The messages and the rules are in NETCODE.md under Force Start.

The code: `CnCNetRoomClass::Ban_Player`, `Set_Locked`, `Set_Auto_Start` (`code/cncnet/cncnetroom.*`), `CnCNetIgnoreListClass`
(`code/cncnet/cncnetignore.*`), `CnCNetLobbyClass::Set_Ignored`, and the file in `code/ui/uicncnetignore.*`.

## The LAN lobby

The LAN lobby shows the same declarations as the CnCNet room, under the options file's `[MultiplayerGameLobby]`
section, with the same mode drop-down, option rows and map filter (`code/lanlobbymode.*`). The host's choice is sent as
one extra game options line, which starts with `L`: the signature as eight hex digits, one character per declared
option, and the mode's name, apart by `|`. The host sends it with the other game options, which it repeats every two
seconds, and a guest that gets a changed line loses its Accept, as it does for any other option the host changes. A guest
whose files give another signature, or no such mode, or whose copy lacks the mode's map code file, sees the reason in the
start note and cannot accept. Older builds do not know this line, so every machine in a LAN game needs the same build.

Both machines apply the choice as the game starts: the launch keys for the map set the match options and the multiplayer
mode, and the map's overlays merge as a skirmish's do. A mode whose `HumanPlayersOnly` is true takes the computer players away.

## Spectators

A person can choose Spectator in the skirmish screen, the LAN lobby and the CnCNet room, and then watches the match without
playing. A spectator takes no start, colour or team, does not count toward the map's starts or the room's seats, and counts as
a person in the room (up to 16 in a LAN game or CnCNet room). The row says Spectator in words in every list. The match uses the
launch file's `IsSpectator` seat: the spectator's house sees the whole map, owns nothing and does not
decide the result. In the modern interface style a spectator has a table of the players, a match clock and a menu of whose
view to see in place of the build panel ([INGAME_UI.md](INGAME_UI.md#spectator-view)).

The shared rules are in `code/spectators.*`: the 16-person cap, who joins as a player or a watcher, the count of sides that
can fight, the "Watching:" line and the host's `/spectators on|off` command. A match needs two sides that can fight
(a computer player is a side, and players of one team are one side). The LAN lobby and the CnCNet room share
`Room_Sides_Problem`: when there is only one side, the start note says so and neither Start nor Force Start goes ahead.
One person alone with no spectator gets the room's usual message instead. A co-op map clears the teams, so its people
are not held back.

- Skirmish: Spectator is the last choice in the country list, after the selectors, on the person's row only. The choice is not remembered. The
  row's start, colour and team are off and the colour button says Spectator. Start needs two sides among the computer players.
- CnCNet room: Spectator is side -3 (`CNCNET_SPECTATOR_SIDE`) in the room's player list; no colour, start or team travel with it.
  A joiner who arrives when every seat is taken becomes a spectator. The host turns spectators off for the room with `/spectators off`,
  which adds the option `Spectators=0` to the room options and puts spectators back on a side. The channel limit rises to 16 once
  a room holds a spectator or more than eight seats; the ninth person on needs the same build as the host, as before. At the match the
  settle step in `cncnetspawn.cpp` gives each spectator a colour after the players, so the spawn file's colours stay unique.
- LAN lobby: the public player list writes house -3 for a spectator and the private request `R-3,<colour>` asks for it (`Net2_Host_Watch`,
  `Net2_Host_Set_Watching`). The host sends `S1` or `S0` after the options to say whether spectators are allowed. A spectator keeps a
  hidden unique colour, because houses are ordered by colour and every machine must order them alike. Seat counts use the players only.
- A mod turns spectators off for LAN and CnCNet with `Spectators=no` in `[Lobby]` of `mod.ini`; the host's command is then ignored.

The LAN lobby's Late Spectators switch lets people watch the match after it has started, with a delay
([REPLAYS.md](REPLAYS.md#late-spectators)). The host sends it after the options, as `W0` or as `W1,` and the
delay in seconds, with `,1` after that when Unlimited is on. A build skips fields it does not know. A change takes back every guest's Accept. It is separate from `Spectators`: a late spectator has no seat in the match.
The CnCNet room has the switch too. It travels as the room option `LateSpectators`, with the text that follows `W` on a LAN.

A match whose only people are spectators does not end at the first defeat as the original game does (`MPlayer_Defeated`): it plays
until one side is left. A match with a person playing ends as before. A spectator cannot share control, vision or chat with a
player: the house has no team and the chat scope of an observer stays the observers'. A player cannot become a spectator
during the match. The result screen lists no row for a spectator and names the spectators on a Watching line; the match menu
lists them under Watching, apart from the players.

Tests: `tests/spectators`, the spectator group of `tests/cncnet/cncnettest.cpp`, `tests/skirmishsetup`, and the autotests
`cncnet-spectator-*.txt`, `lan-spectator-*.txt` and `skirmish-spectator-win.txt`.

## Modes the mod cannot play

A mode whose map code file (`INI\Map Code\<name>.ini`, or the file `MapCodeIniName` names) is not in the mod's folder is
listed with "(unavailable)" after its name and cannot be picked, in the skirmish lobby, the CnCNet room and the LAN
lobby. The line under the mode list says which file is missing. A mode that some declared map names, none of whose maps
the mod has, is unavailable the same way, unless `CustomMapModes` lists it. `[Lobby] UnplayableModes=hide` leaves such modes
out of the lobbies instead; the default is `disable`. A remembered choice of an unavailable mode gives way to the first
mode that can be played. A guest whose host plays such a mode is told in the room's start note.

A declared map whose file the mod lacks is not offered in any mode. The skirmish lobby's startup log has one
`[Lobby] The game mode <name> is disabled` or `is hidden` line for each unplayable mode and one
`[Lobby] The map <file> is hidden` line for each missing map.

A game never starts without the map code file of its mode or the file of an option it turns on: the match is refused
and the log says which file is missing. `INI\Map Code\GlobalCode.ini` may be absent. For Mental Omega the modes without
their own file are Mission Hard and Mission Mental; both use `Co-Op Hard.ini` through the fallback below, and Mission Mental
is also unavailable because the mod has none of its maps. The Gedo Edition's co-op and survival modes use the fallback
too, and its lobby hides four maps the package lacks: `coop_shandpvp`, `coop_ereality`, `shenji` and `deadofnight`.

A mode that `[GameModes]` does not list but a map's `GameModes` names is added from its own section, after the listed
modes. Mental Omega's Gedo Edition lists "Co-Op MO2.0 Easy" while its 56 co-op maps and its section say "Co-Op MO2Easy",
whose `UIName` is "Co-Op MO2.0 Easy". We match a map to a mode by that name, never by `UIName`, so the maps reach the
mode, and the listed mode that no map names and that has no section is dropped as the same mode. A mode whose own map
code file is missing uses the file its section's `CustomIniPath` names (`Defend.ini` for Defend/Survival, `Co-Op Hard.ini`
for the Co-Op MO2 modes) when the mod's `INI/Map Code` folder holds it; `[Lobby] LegacyMapCode=no` turns that off.

## Map names

A mod that declares a lobby has its maps named in one format wherever a lobby shows them: the description the
declaration gives the map, else the map's own name, else its file name read as words. A leading player count such as
`(2) ` is dropped, since the map picker shows the count in its own column. A name in a script the interface font cannot
draw gives way to the next source, and so does a placeholder such as `No Name` or `<none>`. A name written all in one
case, and a name made from a file name, get capitals on its words (`a_hill_to_die_on` gives A Hill To Die On); a name in
mixed case is left as written. The picker sorts the names with numbers by value, and a mode's maps only are listed.
`[Lobby] TidyMapNames=no` shows the names as the files give them. Files are not renamed.

The log line `AUTOTEST lobby settled mode ... offered N` counts only the maps the declaration names in the mode. A custom
mode also offers maps the declaration lacks, among them the snapshots and dumps a player or another test leaves in the
user's folder, so counting them made the number change from one run to the next.

## Co-op and challenge seats

A map the declarations mark `IsCoopMission=true` and offer in the chosen mode fixes the seats, as the client's lobby
does. We read these keys of the map's section:

| Key | What it fixes |
| --- | --- |
| `AllyHouse0`, `AllyHouse1`, ... | The same, for computer players on the people's team. They come before the enemy seats in the lobby rows and in the seat list, and their starts are reserved too. |
| `EnemyHouse0`, `EnemyHouse1`, ... | One computer seat each, `country,color,start`: the country and color as the client numbers them (the same numbers the launch file uses), and the map's start waypoint counted from 0. The list ends at the first number the map lacks. |
| `MinPlayers` | The fewest people who may start the match in the LAN lobby and the CnCNet room; spectators and computer players do not count. A map without the key can be started by one person. |
| `DisallowedPlayerSides` | The countries a person may not take. Random is barred with them, since it could land on one. |
| `DisallowedPlayerColors` | The colors a person may not take. The free color picker is off on such a map. |

and these keys of the mode's section: `CoopDifficultyLevel` (the computer seats' handicap: 0 is the hardest, 2 the easiest),
`ForceNoTeams` and `ForceRandomStartLocations`. A mode's own locks hold on any map; the rest hold on a co-op map.

The lobbies then show:

- The skirmish lobby's first row is the person, on team A, with the countries and colors the map allows, and no start a
  computer seat holds. One locked row follows for each computer seat, with the level, country, color, start and team B the
  map names, and the rows after them are closed. Each locked row says "Set by the map" in its tip. The person's own rows
  come back when a mode or map with no fixed seats is chosen, and the settings file keeps those, not the map's.
- The LAN lobby lists the computer seats after the people as rows the map sets, with the number and difficulty the map
  names, and greys the countries the map bars. The host moves a player who holds a barred country or color to the first
  one allowed. When the match starts, every machine seats the computer players the map names, with those handicaps and
  starts, and puts all the people on one team and the computer players on another when the houses are made.
- A mode with `ForceNoTeams` shows every team as None and locks the team column; `ForceRandomStartLocations` does the
  same for the start column.

- The CnCNet room lists the computer seats as locked rows, as the LAN lobby does. The host takes
  every player off a country, color or start the map keeps and gives them the first one allowed, puts them on no team,
  and refuses a later request for one. The computer seats do not count toward the people the room seats, so a person who
  joins once those are taken watches. The match's launch file seats the computer players after the people, as the client
  writes them (`AIPlayers`, `[HouseCountries]`, `[HouseColors]`, `[HouseHandicaps]`, `[SpawnLocations]`), and every copy
  joins the teams from `[LobbyChoice]`. The game list shows the people's seats only. The host's own computer players
  return with the next map that fixes no seats.

A mod's `[Lobby] CoopEnemiesAllied=no` leaves each computer seat on its own team instead of one team of allies.

The Gedo Edition's "Co-Op MO2Easy" and "Co-Op MO2Hard" write `HHumanPlayersOnly` in their sections; the client reads
nothing from that key, so we do not either, and those modes leave the computer players as they are.

A LAN or CnCNet host with fewer people than the map's `MinPlayers` cannot start: Start is off and the note reads "This map needs 2 people.
Computer players cannot take their place." Every Mental Omega co-op map has `MinPlayers=2`, and its challenge maps have 1. The
maps give units, heroes and entry triggers to each of the two seats, so a seat without a person leaves some of them out of the match.
The skirmish lobby lists a co-op mode only when the mod does not mark it `MultiplayerOnly`; there the start note says how many people the map is made
for, and the match can start. A mod's `[Lobby] CoopMinPlayers=no` lets one person start any of its co-op maps on a LAN; a CnCNet match still needs two
people in the room.

## Player colors

`[MPColors]` in the options file lists the colors the lobbies offer, one `Name=red,green,blue,index` line each. A mod that lists
eight to sixteen of them replaces the lobbies' color list: the names and swatches are the file's, and the number of colors is the
file's too. A color the mod's UI file gives a scheme (`SlotN.ColorScheme`) is drawn in that scheme. Any other is drawn in the
rules' color scheme nearest its swatch, comparing only the first colors of the rules' `[Colors]`, one more than the mod lists, since
the rules put the multiplayer colors first. `lobbycolors` in an autotest script writes each color's name, swatch and scheme. A mod
with fewer than eight colors keeps the stock list.

## Player limits

We do not read `EnforceMaxPlayers`. A map seats as many players as it numbers starts. The game
option Extra Seats lets the skirmish lobby, the LAN lobby and the room seat more, up to 16 in all, and those players start on
open ground ([MULTIPLAYER_MODES.md](MULTIPLAYER_MODES.md#matches-of-more-than-eight-players)). The lobby refuses a game with more people and
computer players than that, and its note says whether more Extra Seats would hold them. A LAN host may start with computer players and no other
person; with no computer players either, the lobby says "Only one player?".

## Random maps of 9 to 16 players

The random map screen offers 2 to 16 players. [Matches of more than eight players](MULTIPLAYER_MODES.md#matches-of-more-than-eight-players) gives the map sizes and the rules for the starts. The lobby reads the player count of the saved seed (`RandMap.Sed`) as the map's numbered starts, so seats, start choices and pins follow it. The seed also carries `[Basic] StartWaypoints=` past 8 players. A guest builds the map from the seed it receives, as before.

## The stock modes

A game whose mods declare no modes gets the modes of `MPModesMD.ini` ([Multiplayer game modes](MULTIPLAYER_MODES.md)) in the
Skirmish, LAN and CnCNet rooms, in the same **Game Mode** drop-down: Battle, Free For All, Unholy Alliance, Megawealth,
Land Rush, Meat Grinder, Naval War and Team Alliance. The names and tips come from the string table. The stock switches
and sliders stay, since these modes set no options. `code/stocklobby.cpp` builds the same declarations a mod's files give,
so the lobbies treat both alike.

- **Maps.** A mode lists the maps whose `GameMode=` list names the mode's map filter. A map with no list is a standard map,
  as in gamemd. The list is in the packet (`MISSIONSMD.PKT`) for the game's own maps and in `[Basic]` for a map file of the
  player's own; a map file whose list names no mode we offer is a standard map too, so it is never lost. The game ships
  some maps again for Megawealth and Land Rush under the same name. Each mode shows only its own copy, so no name carries a
  file name, and a change of mode moves to the copy of the same map when the mode has one. A random map is offered in
  Battle and Free For All only. Some maps, such as Territorial and the other team maps, are listed for Team Alliance alone. A
  lobby that opens in Battle still keeps a remembered map of that kind.
- **Battle** is the first mode and the default. It writes no choice, applies no rules file and sends nothing in a CnCNet
  room, so a player who leaves the list alone plays the match we always set up. gamemd applies `MPBattleMD.ini` here,
  whose `AlliesAllowed=yes` lets the computer players band together. A menu skirmish or LAN game of ours does not.
- **Any other mode** plays under its rules file (`MPDuelMD.ini` and the rest) on every machine. The session keeps the
  mode's name, such as `Megawealth`, which is its label without `GUI:` and the same in every language. It travels in the
  LAN lobby's `LN` line, in the room's `LobbyMode` option with `GameMode=` in the launch file, in a replay's launch text and
  in a save. Loading the save sets the mode again.
- **Free For All** takes the teams away and locks the Allies allowed switch off. **Team Alliance** greys the None team and
  locks alliances during the match. In a skirmish it puts the person on team A and the computer players on team D, as gamemd
  does. In a network room a person without a team joins team A or B, whichever is smaller, and the computer players share a
  team of their own. The teams a skirmish had before come back with another mode.
- **Unholy Alliance** is always played with bases, so the Bases switch is ticked and locked.
- **Cooperative** is left out, with its maps, because its campaign chain and seats are not done.

`[Skirmish] Mode=` in the settings file keeps the skirmish lobby's mode, apart from a mod's `Lobby=`. The CnCNet game list
shows `Standard` for Battle, as before, and the mode's name for the rest.

## Not done yet

- The stock Cooperative mode in the lobbies.

- `MinPlayersOverride`, which sets how many people a room needs, and `MinPlayers` of a map that is not a co-op map.
- Randomized map code (`RandomizedMapCodeIniNames`), `MultiplayerGlobalCode.ini`, the difficulty drop-down's overlays,
  and options that disable sides (`DisallowedSideIndices`).
