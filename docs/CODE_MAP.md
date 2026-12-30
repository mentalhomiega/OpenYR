# Code map

This page says where to start reading. It names files and functions; search for a function by name. Files are
under `code/` unless the path starts with another top-level folder. Comments cite addresses such as `0x55B330`:
they point into `gamemd.exe`, the Yuri's Revenge executable whose behaviour we reproduce.

## Folders

| Folder | What is in it |
|---|---|
| `code/` | The engine. About 1,300 files sit directly in it; the next section groups them. |
| `code/ui/` | The menus and in-game panels: the shell, one folder for each screen in `code/ui/screens/`, the panels in `code/ui/hud/`. |
| `code/audio/`, `code/bink/`, `code/vqalib/` | Sound mixing and streaming, and the two movie decoders. |
| `code/sdl/`, `code/shaders/` | The window, keyboard and mouse layer, and the GPU shaders. |
| `code/cncnet/`, `code/report/` | The CnCNet lobby and tunnels, and the crash report upload. |
| `code/language/` | The program's own string resources. |
| `ui/` | The interface documents (`.rml`), style sheets and images that `code/ui/` loads. |
| `tests/`, `tools/`, `scripts/` | Unit tests and autotest scripts; separate programs such as the launcher and `inicheck`; scripts. |
| `manual/`, `docs/` | The modder's manual and its tooling; the developer and tester guides. |
| `thirdparty/`, `cmake/` | Libraries we build from source; build scripts and source checks. |

## The files in `code/`

| Subject | Main files |
|---|---|
| Start-up and the game loop | `startup.cpp`, `init.cpp`, `conquer.cpp`, `mainloop.cpp`, `logic.cpp` |
| Globals | `globals.cpp`, and the files that start with `_`, such as `_map.cpp` and `_rules.cpp` |
| Rules and types | `rules.cpp`, `ccini.cpp`, `objtype.cpp`, `techtype.cpp`, `builtype.cpp`, `unittype.cpp`, `infatype.cpp`, `weapon.cpp`, `warhead.cpp` |
| Objects and houses | `abstract.cpp`, `object.cpp`, `mission.cpp`, `radio.cpp`, `techno.cpp`, `foot.cpp`, `unit.cpp`, `infantry.cpp`, `aircraft.cpp`, `building.cpp`, `house.cpp`, `factory.cpp` |
| Map and cells | `map.cpp`, `cell.cpp`, `overlay.cpp`, `terrain.cpp`, `tiberium.cpp`, `theater.cpp`, `mapgen.cpp` |
| Movement and pathfinding | `loco.cpp` with one file for each way of moving (`drive.cpp`, `walk.cpp`, `fly.cpp`, `jumpjet.cpp` and others), `findpath.cpp`, `astar.cpp` |
| Combat and powers | `combat.cpp`, `bullet.cpp`, `bullettype.cpp`, `anim.cpp`, `super.cpp`, `attacheffect.cpp`, `temporal.cpp`, `spawnman.cpp`, `slaveman.cpp` |
| Computer players | `house.cpp`, `team.cpp`, `teamtype.cpp`, `taskforc.cpp`, `script.cpp`, `aitrig.cpp`; `computerai.h` for the choice of AI, and `advancedai/` for the Tactician |
| Scenario and triggers | `scenario.cpp`, `trigtype.cpp`, `trigger.cpp`, `tagtype.cpp`, `tag.cpp`, `tevent.cpp`, `taction.cpp` |
| Drawing | `gscreen.cpp`, `tactical.cpp`, `dsurface.cpp`, `voxdrsys.cpp`, `renderscene.cpp` |
| GPU and presentation | `gpudraw.cpp`, `gpumap.cpp`, `gpuvoxel.cpp`, `video.cpp`, `bgfxbackend.cpp`, `renderthread.cpp` |
| Interface | `display.cpp`, `scroll.cpp`, `radar.cpp`, `sidebar.cpp`, `hud.cpp`, `hudelements.cpp`, `gamewindow.cpp`, `options.cpp`, `optionsettings.cpp`, `ui/uishell.cpp` |
| Sound | `voc.cpp`, `vox.cpp`, `theme.cpp`, `audio/audioengine.cpp` |
| Network and replays | `queue.cpp`, `event.cpp`, `session.cpp`, `netdlg.cpp`, `netdlg2.cpp`, `ipxmgr.cpp`, `wspudp.cpp`, `spawner.cpp`, `replay.cpp` |
| Saves | `saveload.cpp`, `savefile.cpp`, `savestream.cpp`, `savemgr.cpp`, `swizzle.cpp`, `savever.h` |
| Test and check hooks | `autotest.cpp`, `autotestgate.cpp`, `agentbridge.cpp`, `statehash.cpp`, `syncrec.cpp`, `drawpure.cpp`, `rendercheck.cpp` |

Check [HELPERS.md](HELPERS.md) before writing a utility. It lists the small ones by job.

## What we kept from the original game

OpenYR is built on a reconstruction of the Tiberian Sun engine ([History](HISTORY.md)), and much of its shape is
Westwood's:

- The flat folder, the class names and the long class chains. Objects run `AbstractClass`, `ObjectClass`,
  `MissionClass`, `RadioClass`, `TechnoClass`, `FootClass`, then `UnitClass`, `InfantryClass` or `AircraftClass`.
  `BuildingClass` branches off `TechnoClass`.
- The screen is one object, `Map`, built from layers that inherit from one another: `GScreenClass`, `MapClass`,
  `DisplayClass`, `RadarClass`, `PowerClass`, `SidebarClass`, `TabClass`, `ScrollClass`, `MouseClass`.
- The `_` files and the `.hh` enum headers, explained in [Rationale](RATIONALE.md).
- Placeholder names such as `field_149C`. We rename one only with evidence ([Style](STYLE.md)).

Keeping the shape lets us compare our code with gamemd and keeps the engine playable while we change it in steps.
[Project direction](DIRECTION.md) says where the object model is going.

## Five walks

### Program start to the first game frame

1. `WinMain` (`startup.cpp`) installs the exception handler, sets the floating point rounding, reads the settings
   needed before there is a window, and starts the renderer and the interface shell.
2. `Main_Game` (`conquer.cpp`) calls `Init_Game` (`init.cpp`), which makes the one-time data, including `Rule`,
   and reads the remaining settings with `OptionsClass::Load_Settings`.
3. `Select_Game` (`init.cpp`) runs the menus. It returns true when a game is to be played.
4. For a new game, `Select_Game` calls `Start_Scenario` (`scenario.cpp`). `Read_Scenario` and `Read_Scenario_INI`
   then read the map: rules overrides, houses, teams, triggers and the objects placed on it.
5. `Main_Game` then calls `Main_Loop` (`mainloop.cpp`) until it returns true.

### One frame

`Main_Loop` (`mainloop.cpp`) does one game frame, in this order:

1. Input. `Process_Player_Input` ticks the interface shell, calls `GScreenClass::Input` and runs hotkeys in
   `Keyboard_Process`.
2. Drawing. `Render_Match_View` calls `GScreenClass::Render`, which shows the state the previous frame left.
3. Logic. `LogicClass::AI` (`logic.cpp`) runs map-wide triggers, the map's own effects, teams, then each object's
   `AI`, then factories and houses.
4. Orders. `Queue_AI` (`queue.cpp`) executes the events that are due.
5. `Frame` goes up by one, and `Sync_Delay` waits out the rest of the frame, taking input and redrawing.

### An order, from the click to the unit moving

1. `Windows_Message_Handler` (`msgloop.cpp`) pumps the window's events. `Handle_Event` (`gamewindow.cpp`) offers
   each one to the interface shell and passes what the shell does not take to `ScrollClass::Handle_Window_Event`
   (`scroll.cpp`).
2. On a left button release over the map, `DisplayClass::Mouse_Left_Release` and then `DisplayClass::Active_Click`
   (`display.cpp`) work through the selected objects.
3. `FootClass::Active_Click_With` (`foot.cpp`) turns the action into a mission. For a cell it works the action
   out again with `What_Action` and ignores the one passed in.
4. `TechnoClass::Player_Assign_Mission` (`techno.cpp`) plays the voice and calls `Queue_Mission` (`queue.cpp`),
   which puts an `EventClass` in `OutList`. Nothing about the unit has changed yet.
5. `Queue_AI` runs `Queue_AI_Normal`, which moves `OutList` to `DoList`. `Execute_DoList` calls
   `EventClass::Execute` (`event.cpp`) for each due event.
6. The `MEGAMISSION` case calls `MissionClass::Assign_Mission` and `Assign_Destination`, which ends in
   `FootClass::Assign_Destination` and the locomotor's `Move_To`.
7. From the next frame, `FootClass::AI` calls the locomotor's `Process`. For a vehicle,
   `DriveLocomotionClass::Process` (`drive.cpp`) goes to `Start_Of_Move`, which asks `FootClass::Basic_Path`
   (`foot.cpp`) for a path. That goes through `FootClass::Find_Path`
   (`findpath.cpp`) to `AStarClass::Find_Path` (`astar.cpp`).

In a network game, step 5 is `Queue_AI_Multiplayer`. It computes a checksum of the game, and sends the local
events stamped to run at least `Session.MaxAhead` frames later. It waits for the other players, and `Execute_DoList` runs
every player's due events in house order, so all machines apply the same orders on the same frame. The checksums
travel with the events, and a difference is reported as out of sync. [NETCODE.md](NETCODE.md) covers the timing.

### A map trigger, from file to action

1. `Read_Scenario_INI` calls `TriggerTypeClass::Read_All` and `TagTypeClass::Read_All`.
   `TriggerTypeClass::Read_INI` (`trigtype.cpp`) reads each trigger's events with `TEventClass::Read_INI`
   (`tevent.cpp`) and its actions with `TActionClass::Read_INI` (`taction.cpp`).
2. A tag joins triggers to things. `Find_Or_Make` (`tag.cpp`) makes a `TagClass`, which makes a `TriggerClass` for
   each linked trigger. `Fill_In_Data` (`scenario.cpp`) lists the map-wide and house tags; cells get theirs from
   `[CellTags]` in `DisplayClass::Read_INI`, and objects from their own map lines.
3. Something calls `TagClass::Spring` with an event: `LogicClass::AI` for timers and globals, `HouseClass::AI`
   for house tags, `FootClass::Per_Cell_Process` for entering a cell, and the code that damages or destroys an
   object.
4. `TriggerClass::Should_Spring` (`trigger.cpp`) asks each event through `TEventClass::operator()`.
5. `TriggerClass::Spring` runs each action through `TActionClass::operator()`, one `TAction_` function for each
   action.

### A settings row, from the menu to its effect

The example is Graphics > GPU rendering.

1. One entry in `Settings[]` (`optionsettings.cpp`) declares the key, the default, the row and its tip for
   `OptionsClass::GpuRender`.
2. `OptionsClass::Load_Settings` (`options.cpp`) calls `Settings_Load`, which reads it from `RA2MD.INI`. A
   setting marked `.BeforeRenderer` is also read in `WinMain`.
3. The page builds its rows from the table (`ui/screens/display/uidisplaydlg.cpp`).
4. On OK, `UIDisplayPresenterClass::Apply_Settings` (`ui/screens/display/uidisplay.cpp`) passes the changed rows
   to `Set_Declared_Settings`, and `UI_Setting_Rows_Apply` (`ui/uisettingrows.h`) sets the member.
5. When the player leaves the options, `OptionsClass::Save_Settings` writes the file. `GScreenClass::Render`
   (`gscreen.cpp`) reads `Options.GpuRender` on each draw.

## Where do I change

| Job | Files to touch | Rules |
|---|---|---|
| An INI key | The member and its default in the class; its reader (`TechnoTypeClass::Read_INI` in `techtype.cpp`, `builtype.cpp` for buildings, `rules.cpp` for global rules); the saved field row below; the manual's key page and change record | [Authoring](../manual/AUTHORING.md), [OpenYR-only keys](OPENYR_KEYS.md) |
| A setting | `options.h` and an entry in `optionsettings.cpp` | [SETTINGS.md](SETTINGS.md#adding-a-setting) |
| An autotest step | A `_Step` function and its `Step_Handlers` entry in `autotest.cpp`; a list in `autotestgate.cpp`; a script in `tests/autotest/` | [AUTOTEST.md](AUTOTEST.md) |
| A HUD element | `hudlayout.h`, `hudelements.cpp`, and `ui/hud/` for a document | [INGAME_UI.md](INGAME_UI.md#adding-an-element) |
| A trigger action | A value at the end of `TActionType` in `taction.hh` (maps store the number); the declaration in `taction.h`; in `taction.cpp` the `_ActionText` entry, the `TAction_` function, its `INVOKE` line, `Action_Needs`, `Attaches_To` and `Action_Needs_Trigger_House` | [Authoring](../manual/AUTHORING.md#lifecycle-records) |
| A saved field | The class's `Serialize` and constructor; `Set_Ref` and `Detach` for a pointer to an object; raise `REVISION` in `savever.h` | [SAVE-FORMAT.md](SAVE-FORMAT.md#versions) |
| A player text | The game's text: a string table label read with `Fetch_String`. Our own: an ID in `language/language.h` and `language/language.rc`, `[[TXT_...]]` in a `ui/` document, or a row's `Label` and `Tip` | [UI_CONSISTENCY.md](UI_CONSISTENCY.md), [GLYPHS.md](GLYPHS.md) |

## Traps

- `Mission` is a property: it reads `CurrentMission`, or the queued mission when there is none, and assigning to
  it calls `Assign_Mission`, which only queues. `PositionCoord`, `Height` and `HealthRatio` also hide calls
  (`object.h`).
- A type is the rules entry and an object is one thing on the map: `UnitTypeClass` against `UnitClass`,
  `TriggerTypeClass` against `TriggerClass`, `HouseTypeClass` (a country) against `HouseClass` (a player).
- `AI` means an object's update for one frame. The computer player's decisions are in `HouseClass` and
  `TeamClass`.
- `LogicClass_AI_Logic_507470` and `LogicClass::Environment_AI` (`logic.cpp`) have no callers. The frame's logic
  is `LogicClass::AI`.
- `Tactical` (`TacticalMap`, `tactical.cpp`) draws the map view. `DisplayClass::TacticalClass` is an input gadget.
- Drawing must leave the game state alone. `drawpure.h` checks it. Some draws read a copy of an object's values
  (`renderscene.h`), so call `ObjectClass::Render_Changed` when you change one of them.
- With `RenderFrameRate` set, several draws happen between two game frames. Count game time with `Frame`, never
  with draws.
- `CellClass::IsToGrowVeins` also marks the cells already taken during a group move order (`Active_Click`).
- Some comments sit above the wrong function or describe an older version of it. Read the body.

### What must stay the same on every machine

A network game and a replay run the same logic from the same orders. If one machine computes something else, the
game is out of sync.

- Player input never changes game state directly. It queues an `EventClass`, and `Execute` validates what arrives.
- Draw random numbers from `Scen->RandomNumber`, in the same order everywhere ([HELPERS.md](HELPERS.md#random-numbers)).
- Time things with `Frame`, not the system clock.
- Do maths through `simmath.h` and `gmmath.h`. The `simmathlint` test refuses direct runtime calls.
- Keep `PlayerPtr`, the selection, the view and presentation settings out of decisions that change the game.
- Object lists run in a fixed order, and `LogicClass::AI` keeps gamemd's skip when an object leaves the list during
  its own update. Do not fix that without evidence.
