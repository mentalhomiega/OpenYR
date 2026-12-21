# OpenYR

OpenYR is an open-source engine for *Command & Conquer: Red Alert 2 — Yuri's Revenge*. It
builds on [OpenTS](https://github.com/OpenTS-Developers/OpenTS), the community rebuild of the
Tiberian Sun engine, and extends it until it runs Yuri's Revenge (version 1.001) from the game's
own data files, behaving as the original does.

The goal is the same as OpenTS's: a playable engine that people can read, fix and extend,
without patching the original executable.

OpenYR is an independent community project. It is not affiliated with or endorsed by Electronic
Arts, and it contains no game assets: you need your own copy of Yuri's Revenge to play.

> **Status: play-test.** OpenYR plays skirmish and campaign missions of Yuri's Revenge and the
> Red Alert 2 missions, with a classic and a modern menu style. Scripts take every one of
> these missions to a win and check menu layouts, and testers have played builds on their own PCs.
> A person has not played every mission to its end, so expect bugs and missing features. It is
> not yet a full replacement for the original game.

## What works

Skirmish games start, play and end with the original rules, art, sounds and maps. Among the
parts already rebuilt to match Yuri's Revenge:

- **Interface:** the tabbed sidebar, command bar, radar layout, cursors, fonts, rank insignia,
  health bars, string tables and the announcer.
- **Factions and economy:** countries and their bonuses, ore and gems, Slave Miners, Chrono
  Miners, ore purifiers, cloning vats, grinders and Bio Reactors.
- **Combat:** Yuri's Revenge armor and weapon rules, mind control, Ivan bombs, temporal weapons,
  radiation, parasites (terror drones and giant squids), magnetrons, gattling weapons, prism
  towers, garrisons, Tank Bunkers, open-topped transports, ship sinking and the Iron Curtain.
- **Superweapons:** nuclear missile, lightning storm, Chronosphere, Iron Curtain, Genetic
  Mutator, Psychic Dominator, paradrops and spy planes.
- **Units:** naval units and shipyards, carriers, V3 and Dreadnought missiles, jumpjets such as
  the Rocketeer, Siege Choppers, spies and their disguises, and deployable units.
- **Computer players:** base planning by side and country, team scripts, and use of bunkers,
  Battle Bunkers and Bio Reactors.

[INI checker](docs/INICHECK.md) reports the rules keys the engine does not read. Many keys that Ares and Phobos add for mods such as Mental Omega are read as well. They have no effect on stock data.

## Installing

OpenYR needs 64-bit Windows and the data files of an installed copy of Yuri's Revenge, for example from *Command & Conquer: The Ultimate Collection* on Steam or the EA App. It changes nothing in that folder.

1. Download `OpenYR-beta<N>-Setup.exe` from the [releases page](https://github.com/mentalhomiega/OpenYR/releases).
2. Run it. The setup is not signed, so Windows may say that it protected your PC; for a file you downloaded from our releases page, choose More info, then Run anyway. The setup finds your Yuri's Revenge install, installs OpenYR to `C:\Games\OpenYR` (an install an earlier setup made under `%LOCALAPPDATA%\Programs\OpenYR` is updated where it is) and adds a Start Menu entry and, if you keep the box ticked, a desktop shortcut. It needs no administrator rights.
3. Start **OpenYR**. The launcher starts the game. You choose mods in the game, under Options > Mods. The game offers newer betas on its title menu; [the launcher page](docs/LAUNCHER.md) describes the update and what to do when it fails.

If you cannot run the setup, each release also has a zip. Extract it inside your Yuri's Revenge folder, next to `gamemd.exe`, and start `Play.bat`. The zip is not updated by the in-game update.

Settings and saves are in the `user` folder inside the OpenYR folder. Most settings are in the options screens; [the settings page](docs/SETTINGS.md) lists them with their keys and defaults, and [the keyboard page](docs/KEYBINDS.md) lists the key bindings.

## Running a build

To run a build you made yourself, start `OpenYRGame.exe` and name the Yuri's Revenge folder with `-DATADIR` and a folder for your settings and saves with `-USERDIR`:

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

Campaign missions start from the in-game menu (Single Player, New Campaign). Scripted tests in `tests/campaign` take every Yuri's Revenge and Red Alert 2 mission they cover to a win by forcing what each map's triggers wait for, and the menus have layout tests. Neither replaces a person playing a mission through; the play-test notes shipped with each build list what testers have been asked to play.

For a game with other people, choose Multiplayer in the main menu: the built-in CnCNet lobby (experimental), the CnCNet client, or a local network. Skirmish, LAN games and rooms in the built-in lobby seat up to 16 players; the CnCNet client's own rooms take 8. [The CnCNet testing page](docs/CNCNET_TESTING.md) describes the client route and which lobby options to avoid. [Replays](docs/REPLAYS.md) and [the colour-blind correction](docs/COLOURBLIND.md) have their own pages.

If something breaks, press Escape and choose Report Problem. [The play-test notes](docs/TESTERS.md#reporting-a-problem) say what to send.

## Building

OpenYR builds like OpenTS: for Windows with Visual Studio 2022 and CMake.
[Building OpenTS](docs/BUILDING.md) lists the exact requirements, commands and outputs.

## Documentation

The [manual](manual/) documents runtime behavior, INI configuration and engine internals, and
`manual/changes/` lists each change. [docs/](docs/README.md) holds the guides for testers and
developers.

## Contributing

OpenYR follows the OpenTS rules for code, comments and documentation: see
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
