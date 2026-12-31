# Automated playtesting: the agent bridge

The agent bridge lets a program outside the game play a match one step at a time. We use it to find soft-locks, triggers that never spring, crashes, desyncs and missions that run far too long, by playing the campaign without a person. Scripted tests ([AUTOTEST.md](AUTOTEST.md)) check what a test author thought of. An agent that plays checks what the mission lets a player do.

The bridge is off unless the game is started with `-AGENTBRIDGE=<name>` in an unattended run (`-AUTOTEST=<script>`). Without the switch no bridge code runs, and the game plays, logs and saves exactly as before.

## Starting a bridged game

`scripts/run_autotest.ps1`, in the tools workspace that hosts this tree, starts the game hidden with its muted settings and a launch file. Give it an empty script and the switch:

```
powershell -File scripts/run_autotest.ps1 -Script empty.txt -Build agent62 -Map EMIGDAL.MAP -Mods MentalOmega -Campaign -Uncapped -Seconds 1500 -AgentBridge my-pipe
```

`scripts/playtest/env.py` does this and connects. `-Uncapped` removes the frame limit, so a step takes as long as its frames need on this machine.

The game creates the Windows named pipe `\\.\pipe\<name>` when it reads the switch, before the match loads, and waits for one client when the match has started. A name is 1 to 64 letters, digits, `-`, `_` or `.`. The pipe rejects clients on other computers, so nothing outside this machine can reach it. The game ends with an exit code other than 0 when:

| Cause | Exit code |
| --- | --- |
| The pipe name is not valid or the pipe cannot be created | 2 |
| The match is a network game | 3 |
| The client closes the pipe or a reply cannot be written | 4 |
| No client connects within 3 minutes, or none sends a command for 20 minutes, or the match ends before a client connected | 5 |

On other platforms than Windows the switch is read and the game stops with code 2.

## The protocol

One line is one JSON object, in UTF-8, at most 1 MiB. The client sends commands and the game answers each with one line. When a client connects the game sends two lines: a hello (`{"ok":true,"hello":true,"protocol":1,...}`) and an observation tagged `ready` that holds the full trigger list. The client may put `"tag"` in any command; the reply repeats it.

| Command | Fields | Effect |
| --- | --- | --- |
| `observe` | `full`, `grid` | Replies with the observation. `full` adds the whole trigger list with the events and actions of each trigger. `grid` (0 to 64, default 12) sizes the coarse map; 0 leaves it out. |
| `step` | `frames` (1 to 100000, default 1), `actions`, `render` | Issues the actions, plays that many frames, and replies with the observation and one result for each action. |
| `reset` | `mod`, `map`, `campaign`, `difficulty`, `seed` | Refused by the game. A process plays one scenario, so the runner (`env.py`) starts a new game for a reset. The fields are the ones the runner reads. |
| `coverage` | `invulnerable`, `credits`, `reveal` | The test-only logic coverage mode, described below. Replies `{"ok":true,"coverage":bool}`. |
| `script` | `line` | Carries out one line of a test script ([AUTOTEST.md](AUTOTEST.md)), written without its frame number, at the frame the match stands at, and replies `{"ok":true,"script":bool}`. False for a wait, which only a script can hold. The same line in a script at that frame does the same thing, so a run made this way can be written down as a script. |
| `save` | `name` | Writes a save game of the running match (letters, digits, `-`, `_` and `.`, at most 64) into the game's saved-games folder, and replies `{"ok":true,"saved":bool}`. A new game can start from it. |
| `seat` | `house` | Turns the bridge to that house of a skirmish: observations and orders are then that house's. A computer seat is played by a person from then on, so one client can play both human seats of a co-op map. Replies `{"ok":true,"seat":bool}`. |
| `quit` | | Replies `{"ok":true,"bye":true}` and ends the game with code 0. |

A reply is `{"ok":true,"tag":...,"results":[...],"obs":{...}}` or `{"ok":false,"error":"..."}`. A command that does not parse, or names an action that does not exist, gets an error and changes nothing.

`render` (on `step` and `observe`) is a boolean that stays set until the next command that names it. `false` skips the per-frame draw, which makes a run about 1.3 times faster on a large mission; the state hashes are the same with and without it. `scripts/playtest/env.py` sends `false` unless it is created with `render=True`.

### How a step runs

The game runs inside its normal main loop. The bridge acts once per frame, after the frame's logic and before its queued events run, in the place the scripted steps run. A step issues its actions in that place, then lets `frames` frames pass, and replies from the same place after the last one. The reply's `frame` is therefore `frames` more than the frame the actions were issued on. Between steps the game is stopped; it does not advance on its own.

The game plays as many frames as the machine allows, with the window hidden and the real keyboard and mouse ignored, as in any unattended run. A step of 30 frames is two seconds of game time at the normal speed.

### Actions

Orders go through the paths a player's input takes: production, placement, sell, deploy, stop and scatter are queued events, and unit orders are queued missions. They run the next time the game runs its event queue, so an order given in a step takes effect in that step's first frame. The bridge does not change the simulation directly, and an order that a player could not give is refused with a reason in the step's results.

| `type` | Fields | Order |
| --- | --- | --- |
| `produce` | `name` | Start or resume building a type, as a click on its cameo does. |
| `abandon` | `name` | Cancel the type's production and refund it. |
| `place` | `name`, optional `x`, `y` | Place a finished structure. Without a cell the first legal cell around the first construction yard. For a finished vehicle, soldier or aircraft, send it out of its factory. |
| `deploy` | `ids` | Deploy each object (a construction vehicle, for example). |
| `sell` | `ids` | Sell each structure. |
| `repair` | `ids` | Turn the repair wrench on for each damaged structure that is not repairing yet (a structure that already repairs is left alone). Refused for anything the wrench cannot repair. |
| `move` | `ids`, `x`, `y` | Move to a cell. Where an object cannot reach the cell it goes to the nearest one it can, as after a click there. |
| `attack_move` | `ids`, `x`, `y` | Move to a cell, chosen as for `move`, and attack what comes into range. |
| `attack` | `ids`, `target` | Attack one object. |
| `guard` | `ids` | Guard where they stand. |
| `stop` | `ids` | Stop and go idle. |
| `scatter` | `ids` | Scatter. |
| `select` by type | `name`, optional `x`, `y` | With no `ids`: select the object of that type nearest the cell, of any house, as a click on a marked object does. Missions that ask the player to pick one of two task forces tag such an object. |
| `harvest` | `ids` | Send each harvester to work (the Harvest mission). Refused for anything that is not a harvester. |
| `select` | `ids` | Select exactly these objects. Orders carry their own ids, so selecting is only for the view. |
| `capture` | `ids`, `target` | Send each infantryman that can capture buildings (an engineer) to capture the building. |
| `superweapon` | `name`, optional `x`, `y` | Press a superweapon or special-action cameo the player has (the `supers` list of the observation), as a click on it does. A weapon that needs no target (a hero choice, a power the mission hands over) fires at once; an aimed one needs `x` and `y`. Refused when it is not present, not charged or suspended. |
| `ability` | `ids`, `target` | The special weapon of a mind controller (an object marked `mind_control` in the observation), aimed at the target even where the game would offer no click. Refused for anything that does not take its target over. |
| `interact` | `ids`, `target` | The click a player makes on the target: enter or board it, capture it, or attack it, whichever the game offers that object. Refused when the game offers nothing. |

An `id` is the number an observation gives an object. It identifies the object for as long as it exists. An action's result is `ok` (or `ok <n>` when it ordered `n` objects), or `refused: <reason>`.

### The observation

| Field | Content |
| --- | --- |
| `frame`, `scenario`, `house` | The game frame, the map name and the player's house. |
| `credits`, `power` | Money, and the power `output` and `drain`. |
| `score` | `kills` and `losses` of structures and units, and `value`, their sum. |
| `own` | The player's objects, with those of the houses a mission gives to the player (`PlayerControl=yes`): `id`, `type`, `kind` (building, unit, infantry or aircraft), `x`, `y`, `hp`, `max_hp`, `mission`, `role` and `can_deploy`; `mind_control` is present and true for an object whose weapon takes its target over. |
| `supers` | The superweapon and special-action cameos the player has: `name`, `ready` (charged and not suspended), `needs_target` (false when a press fires it) and `charge` (0 to 100). |
| `enemies` | Objects of houses that are not allied with the player and that stand on ground the player has uncovered, at most 4000: `id`, `type`, `kind`, `house`, `x`, `y`, `hp_percent`. |
| `allies` | Objects of houses allied with the player that stand on ground the player has uncovered (an allied computer house's units and buildings), at most 4000, in the shape of `enemies`. A mission fails when one it protects is destroyed, so an agent that guards it reads it here. The player's own objects are in `own`. |
| `options` | Every type the sidebar offers, which the player may build and has a factory for, with `class` (structure, vehicle, soldier or aircraft), `cost`, `role`, `progress` (percent, or -1), `ready` (finished and waiting to be placed), `producing`, and `anti_air` (present and true when a weapon of the type can hit aircraft). |
| `triggers` | `total` and `sprung` counts, and `new`, the triggers that sprang since the last observation, each with `name`, `given`, `fired`, `first` and `last` frame. With `full`, `all` lists every trigger with its house, whether it is enabled, and its event and action numbers. |
| `timers` | The mission timer: `left` in frames (-1 when it does not run) and its label text. |
| `messages` | Mission text shown since the last observation, each as `frame: text`. |
| `variables` | The numbers of the local and global variables that are set. |
| `input_locked` | True while the mission has locked the player's input, as a cutscene does. Orders still work through the bridge, but a person could not give them. |
| `game_over` | `null`, or `{"won":bool,"frame":n}`. When the match ends the game replies once with the final observation, and then answers `observe` and `quit` only. |
| `state_hash` | The game's own hash of the state that decides play (`Compute_Sim_State_Hash`): sixteen hex digits, the state word then the target word. |
| `map` | The playfield `width` and `height`, the playable region (`local_*`), `explored_percent`, and `grid` by `grid` blocks over the playable region with the percent explored and the number of own and visible enemy objects in each. |

A `role` is one of builder (a construction yard or a deployable construction vehicle), power, refinery, factory, barracks, airfield, radar, wall, defense, harvester, combat, support or other. It comes from the type's rules, so it follows a mod's rules.

## Logic coverage mode and starting from a save

Both are for tests. They exist so that a run can walk a mission's trigger chain even when the explorer would lose a fair fight, which separates "the mission's logic is broken" from "the bot cannot win the fight".

The `coverage` command turns on any of three things, and each is off unless asked for:

- `invulnerable`: the player's objects take no damage from unforced hits, including hits that would deal no damage (the game lifts those to one point), and are not crushed by vehicles. A forced hit that an enemy object deals, such as a drone's or hunter-seeker's strike, is stopped too. A forced hit with no enemy source, such as a mission script's own kill, still lands.
- `credits`: the player's money is topped up to that amount every second.
- `reveal`: the whole map is revealed, again every 30 seconds.

The mode needs the bridge, so it needs an unattended run, and a network game is refused as always. It is not part of a save and does not touch the sync check. Without the command nothing is different; `AgentBridge_Protects` is false in every game that did not ask. `env.py` sends it for `reset(options={"coverage": {"invulnerable": True, "credits": 50000, "reveal": True}})`.

A `save` command writes a save of the match, and a game started with the launch file settings `LoadSaveGame=yes` and `SaveGameName=<file>` resumes it, which is what the game's own spawner does. The runner's `reset(options={"save": "NAME.SAV"})` writes those settings, so a run can begin in the middle of a mission. Coverage mode has to be asked for again after a load.

## Safety and compatibility

- The pipe is local to the machine and accepts one client. The game never opens a network connection for the bridge.
- A network game, or a campaign or skirmish that turns into one, is refused: the game stops with code 3.
- The bridge reads state and queues events through the paths a player's input uses. It changes no simulation state of its own, and it computes the state hash only to report it. It does not take part in the network checksum.
- The bridge needs an unattended run, which already ignores input and keeps the window hidden. A run without `-AGENTBRIDGE` takes no bridge code path other than testing a flag, so logs and saves are the same as before.
- Saves and replays are not read or written by the bridge.

## Tools

The scripts in `scripts/playtest/` are in our workspace outside this repository.

| File | Purpose |
| --- | --- |
| `scripts/playtest/env.py` | `OpenYREnv`, a Gymnasium-style environment: `reset(options={"map":..., "mod":...})`, `step(actions)`, `observe()`, `close()`. It starts the game through `run_autotest.ps1`, waits while someone is playing a game on the PC (`scratch-agent/user-game.ps1`), and reports a crash with the crash reports and the log's tail. `bin_copy=<folder>` runs a copy of the build's `bin\Release` folder (passed to `run_autotest.ps1 -BinDir`), so two games can play at once. |
| `scripts/playtest/explorer.py` | The agent. It deploys a construction vehicle (and builds a new one when the yard is gone), keeps power positive, builds refineries, harvesters, barracks, factory and defenses, and makes combat units. Its army answers attackers near the base, pulls units under 30 percent health back, and visits the places a trigger waits for (`hints.py`) before it attack-moves toward the nearest visible enemy or the least explored block. Engineers follow the army and capture a visible enemy building of the type the objective text names once no enemy unit stands near it. Text with "hold", "survive" or "defend" makes the army stay put. It presses superweapon and special-action cameos that are ready (a no-target cameo at once, an aimed one at the densest group of visible enemies away from our own objects), sends a mind controller at the nearest enemy vehicle or soldier and deploys it for its psychic wave when soldiers crowd it, and guards what a losing trigger needs: our buildings and allied objects of those types (the `allies` list) get the whole army when an enemy soldier comes within 18 cells and a home guard of 40 percent of the army otherwise. With the economy rules a base saves for a refinery it lost before it makes more fighters, keeps power 80 ahead of its drain, builds the dearest fighters it can afford, and builds a second factory and barracks, tech buildings and more defenses once money floats. An enemy that takes four attack orders without losing health is not a target again. It also sends attack waves and defends locally (both below), caps medics and mechanics (at most 2 plus a tenth of the army), builds more harvesters with the economy rules, and cancels a finished structure the game never lets it place (it blocks the whole structure queue). It reads the plan's `posts` and `units` (below) and queues extra production orders behind a running one while money floats over 3000 (`queue`: at most 4, counted by the explorer itself). Over 5000 it builds a third factory and barracks. It saves for one more refinery when money is short and the miners outnumber the refineries, keeps up to a fifth of the army as siege artillery (`mix`; `unitstats.py` reads the weapon ranges from the mod's rules), and makes a wave against a target ringed by 3 or more defense buildings wait for 80 fighters. |
| `scripts/playtest/explorer.py` features | Each part of the explorer is a named feature (`explorer.FEATURES`): `protect`, `dodge`, `retreat`, `defend`, `localdefend`, `assault`, `harvest`, `click`, `sneak`, `supers`, `abilities`, `guards`, `goals`, `hints`, `econ`, `waves`, `queue`, `mix`, `repair` (the wrench for damaged structures, production structures first) and `throughput` (a second factory and barracks as soon as the money is there, saving for them). `run.py --disable a,b` switches features off (a run for an ablation) and `--enable waves` switches the one that is off by default on; `sweep.py` takes the same options. Dodging is off in coverage mode, where crushes are blocked anyway. |
| `scripts/playtest/goals.py` | Reads a map's trigger graph (which trigger enables, forces or destroys which, which actions set the variables others wait for, which actions win) and derives the mission's chain and its goals: enter a cell, destroy, touch or infiltrate a tagged object, destroy a house or the buildings a house needs, own a type, wait. `goals.py <mod> <map>` prints them, `goals.py <mod> --all` counts them. The explorer follows the nearest-to-the-win armed goal; a run's report holds how far along the chain it got. |
| `scripts/playtest/hints.py`, `mapinfo.py`, `modfiles.py` | Read a mod's campaign missions (`BATTLEMO.INI`) and a map's triggers from the mod's MIX files, and list the cells and objects that player-caused trigger events wait for. `mapinfo.py <mod> <map> [trigger]` prints triggers with their events and actions by name. |
| `scripts/playtest/run.py` | Plays one mission with the explorer and writes `<label>.json`, `<label>.md`, the action trace and the game log to `scratch-agent/playtest/runs/`. `--determinism` plays the recorded actions again and compares the state hashes. |
| `scripts/playtest/sweep.py`, `sweep_report.py` | Play every campaign mission of a mod, two at a time in `scratch-agent/playtest/bin-1` and `bin-2`, with a replay check of the first frames, and write the findings as `SWEEP.md`. `sweep.py` waits between runs while `scratch-agent/user-game.ps1` reports a game being played on the PC, and goes on when it stops. `econ_report.py` compares money, refineries, harvesters and army size over time between sweeps (the report's `econ` snapshots also carry `spent`, the cost of the produce orders sent). `sweep.py --coverage` plays in the logic coverage mode, and the report puts phase 2, the fair pass and the coverage pass side by side. |
| `scripts/playtest/record_all.py`, `dataset.py`, `bc.py` | Record every scripted campaign win as a trace, count a dataset of traces (episodes, steps, the share of actions the bridge can express), and train and run a small behaviour-cloning policy (PyTorch, in a venv under `scratch-agent/playtest/venv` only). `run.py --dump-steps` adds the explorer's own episodes to the dataset. |
| `scripts/playtest/explorer.py` waves and defense | With `localdefend` (on), an attack on the base is answered by the soldiers within 20 cells of the nearest attacker, two for each enemy soldier and at least four, instead of every soldier within 30 cells of the base. With `assault` (on), once 20 fighters are free after frame 3600 most of them leave as one wave for the nearest enemy production building (else the nearest building, else the nearest enemy), in legs of 26 cells that wait for 70 percent of the wave to arrive, with a quarter kept home. A wave ends when 35 percent or less of it is left, after 7200 frames, or when nothing is left to attack; a wave that makes no headway for two looks gives its target up. Civilian buildings and walls are never targets. The enemy places come from what is in sight and, for the houses that fought us or that a "destroy house" goal names, from the map's placements. |
| `scripts/playtest/plans.py`, `scripts/playtest/plans/<MAP>.json` | A mission's plan, read by `run.py` and passed to the explorer (`--no-plan` plays without). Every key is optional: `enemy_houses`, `protect` (`types`, `points`, `allies` for an escort mission), `home_guard` (share of the army posted at what is protected), `assault` (`enabled`, `min_army`, `after_frame`, `keep_share`, `route`, `targets`), `hold`, `waypoints` (visited in order, each with `x`, `y`, `mode`, `after_frame`, `until_trigger`), `build`, `avoid`, `air_threat_from`, `aa_defenses`, `max_frames` and `wall_seconds` (for a mission whose win comes late), `posts` (`x`, `y`, `after_frame`, `until_frame`, `share`, `radius`: from that frame a share of the army goes to the cell and holds it; STROPH's final attack comes along a known road; `building` holds our nearest building of a type regex instead of a cell, so STROPH's barracks has a guard), `mind` (`types`, `point`: a mind controller walks to the point, then orders the takeover of the object of that type it sees), `units` (the unit mix: `anti_air` or a type `match` regex, a `share` of the army, `after_frame`, `until_frame`), and the debugging keys `log_every`, `log_options` and `log_allies` (where allied units die, and the enemy clusters). Plans exist for Allied 01: Red Dawn Rising (AREDDAWN), Allied 03: Road Trippin' (AROADTRIP), Allied 11: Panic Cycle (APANIC), Allied 14: Puppet Master (APUPPET), Epsilon 01: Peacekeeper (EPEACE) and Special Ops CO9: Trophy Hunter (STROPH). |
| `scripts/playtest/chain_compare.py` | How far each mission's chain got in two sweeps. |
| `scripts/playtest/record_script.py` | Plays a scripted campaign win (`tests/campaign/win-*.txt`) with the bridge watching and saves, for each script line, the observation before it and the line as bridge actions. Lines that change the game by force are saved as `force` entries. |
| `scripts/playtest/selftest.py`, `selftest_orders.py` | Check the protocol, and that orders and sights match a mouse player's, against a real game: they need game data. |
| `scripts/playtest/live.py`, `tactics.py`, `plays/<name>.py` | Play one mission by hand from a shell. `live.py serve` keeps the game stopped between orders and `live.py do` sends it Python lines, with standing rules (build, train, repair, defend) and squad helpers from `tactics.py`. Orders are held while the mission has locked the input. Every order is written to `scratch-agent/playtest/live/<name>.json`, which `live.py replay` plays again; `live.py play <name>` plays a finished script. `stockmap.py` and `layout.py` print the triggers and positions of the original campaigns' maps. |

A report holds the outcome (won, lost, timeout, stalled, wall_limit, crash or error), the frame and play time, the triggers by frame, the triggers that never sprang with their event and action numbers, the stalls (stretches with no trigger, no score change and no new ground explored), the refused actions, the mission text and a state hash every 300 frames.

## Tests

`tests/agentprotocol` is a unit test of the message parsing and the observation JSON; it needs no game data and runs in `ctest`. `tests/autotest/agentbridge-protocol.txt` is a manual script: it names the command that plays a real match through the bridge and checks it, and `agentbridge-orders.txt` names the one that checks orders and sights.
