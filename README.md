# OpenYR

OpenYR is an open-source engine for *Command & Conquer: Red Alert 2: Yuri's Revenge*. It runs
the game from your own copy's data files, follows the rules of version 1.001, and adds map zoom,
higher frame rates, new menus and matches of up to 16 players. It is built on
[OpenTS](https://github.com/OpenTS-Developers/OpenTS), the community rebuild of the Tiberian Sun
engine. The aim is a playable engine that can be read, fixed and extended without patching the
original executable.

OpenYR is an independent community project. It is not affiliated with or endorsed by Electronic
Arts, and it contains no game assets: you need your own copy of Yuri's Revenge to play.

> **Status: play-test.** Our test scripts win every campaign mission of Yuri's Revenge and Red
> Alert 2, and testers play builds on their own PCs. No person has yet played every mission to
> its end. Expect bugs and missing features; OpenYR does not yet replace the original game.

## What you can play

- Skirmish on the original maps, with up to 16 players. Computer players build bases, field
  teams and use superweapons. Each one plays as the original does (Classic) or uses one of our two
  other computer AIs, Improved and Tactician.
- The Yuri's Revenge and Red Alert 2 campaigns, under Single Player > Campaign.
- Matches with other people from the Multiplayer menu, over a local network or CnCNet. The
  CnCNet lobby built into the game is experimental. It and LAN games seat up to 16 players;
  rooms of the CnCNet client take 8.
- Mods and mission packs, installed and turned on under Options > Mods. OpenYR reads many of the keys that Ares and
  Phobos add for mods such as Mental Omega; they change nothing in the stock game. The
  [INI checker](docs/INICHECK.md) lists the keys of a rules file that OpenYR does not read.
- [Replays](docs/REPLAYS.md) of skirmishes and multiplayer matches, [color-blind correction](docs/COLOURBLIND.md) and
  [rebindable keys](docs/KEYBINDS.md).

## Installing

OpenYR needs 64-bit Windows and an installed copy of Yuri's Revenge, for example from
*Command & Conquer: The Ultimate Collection* on Steam or the EA App. It reads the game's files
and changes nothing in that folder.

1. Download `OpenYR-beta<N>-Setup.exe` from the
   [releases page](https://github.com/mentalhomiega/OpenYR/releases).
2. Run it. The setup is not signed, so Windows may say that it protected your PC. If you
   downloaded the file from our releases page, choose More info, then Run anyway.
3. Start **OpenYR** from the Start Menu or the desktop.

The setup finds your Yuri's Revenge install and puts OpenYR in `C:\Games\OpenYR`, without
administrator rights. If an earlier setup installed it under `%LOCALAPPDATA%\Programs\OpenYR`,
it is updated there. The title menu offers newer betas; [the launcher page](docs/LAUNCHER.md)
says what to do when an update fails.

If you cannot run the setup, take the zip from the same release. Extract its folder inside your
Yuri's Revenge folder, next to `gamemd.exe`, and start `Play.bat`. The zip gets no in-game
updates.

Settings and saves are in the `user` folder inside the OpenYR folder. See
[Settings](docs/SETTINGS.md) for every option and its key.

## Problems and testing

If something breaks, press Escape in the game and choose Report Problem.
[The play-test notes](docs/TESTERS.md) say what to try, what is already known and what to send
with a report. For matches through the CnCNet client, read
[the CnCNet testing page](docs/CNCNET_TESTING.md) first: some lobby options do not work yet.

## Running a build

Start the `OpenYRGame.exe` you built with `-DATADIR` naming the Yuri's Revenge folder and `-USERDIR` naming a folder for settings and saves:

```
OpenYRGame.exe -DATADIR="C:\Games\Yuri's Revenge" -USERDIR="C:\Games\OpenYR-user" -SPAWN -WIN
```

Without `-SPAWN` the game opens its main menu. With it, the game starts the skirmish described by `SPAWN.INI` in the user folder:

```ini
[Settings]
Name=Commander
Scenario=XMP08T2.MAP
Side=0
Color=0
AIPlayers=1
Credits=10000

[HouseCountries]
Multi2=8

[HouseColors]
Multi2=1
```

`Side` and the `HouseCountries` entries are country numbers, counted from 0 in the order of the rules' `[Countries]` list. In the stock rules they are 0 America, 1 Korea, 2 France, 3 Germany, 4 Great Britain, 5 Libya, 6 Iraq, 7 Cuba, 8 Russia and 9 Yuri. [The launch file page](manual/content/formats/spawn-ini.md) lists every key.

The scripts in `tests/campaign` win a mission: the `-play` and Red Alert 2 ones by orders, the others by forcing whatever the map's triggers wait for.
They do not replace a person playing it through.

## Building

OpenYR builds with Visual Studio 2022 and CMake, 64-bit only.
[Building OpenYR](docs/BUILDING.md) lists the requirements, commands and outputs.

## Documentation

The [manual](manual/) covers how the game behaves, the INI keys and the engine's internals, and
`manual/changes/` records each change. [docs/](docs/README.md) holds the guides for testers and
developers.

## Contributing

OpenYR follows the OpenTS rules for code, comments and documentation:
[CONTRIBUTING.md](CONTRIBUTING.md), [AGENTS.md](AGENTS.md) and [Style](docs/STYLE.md).
Never commit game assets, original binaries or decompiled code.

## Credits and license

OpenYR is built on [OpenTS](https://github.com/OpenTS-Developers/OpenTS) and the
[TibSun](https://github.com/OpenTS-Developers/TibSun) reconstruction, which in turn rest on
Electronic Arts' GPL-released source for related Command & Conquer games.
[ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md) thanks the people and projects behind that work.

OpenYR is licensed under the GNU General Public License, version 3 or later. Material derived
from Electronic Arts source remains subject to the additional GPL Section 7 terms in
[LICENSE.md](LICENSE.md). Builds that contain code adapted from
[Phobos](https://github.com/Phobos-developers/Phobos) are under GPL-3.0-only, because Phobos
is. [Third-party notices](THIRD_PARTY_NOTICES.md) list bundled dependencies and their licenses.

*Command & Conquer*, *Red Alert* and *Yuri's Revenge* are trademarks of Electronic Arts.
