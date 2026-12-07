# Performance reworks: designs and order

This page ranks the large performance reworks by gain for the work they need, and gives each one a design, its
risks, a first step and an expected gain. It is a plan: none of the designs below is built unless the page says so.
[PERFORMANCE.md](PERFORMANCE.md) holds the measurements, [GPU_MAP.md](GPU_MAP.md) and
[GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md) the GPU stages that are done, and
[RENDER_THREAD.md](RENDER_THREAD.md) the render thread.

## Where a frame goes now

Timed on 2026-12-06 with no other game running, plain 64-bit Release, 3840x2160 map view at the furthest zoom a
player can reach, no input, no frame limit, one draw for each game frame, `GpuRender=yes`, `GpuVoxels=yes`. Times
are ms a game frame, means of two or three runs.

| Scene | Frames a second | Logic | Draw | Of the draw: object walk | Of the draw: present |
|---|---:|---:|---:|---:|---:|
| Mental Omega Epsilon 22 "Unthinkable" (ETOTAL), the headline | 207 | 2.27 | 2.34 | 1.01 | 0.78 |
| The same, `GpuVoxels=no` | 202 | 2.27 | 2.46 | 1.10 | 0.83 |
| Mental Omega Epsilon 24 "Babel" (EMIGDAL) | 186 | 2.74 | 2.44 | 0.83 | 0.89 |
| Gedo Edition `coop_paradoxPVP` | 74 | 9.2 | 3.7 | 1.43 | 1.13 |
| Stock large battle (XMP04T8) | 914 | 0.31 | 0.74 | 0.20 | 0.30 |

Logic by phase in the same runs (ms a game frame; `threat`, `pathfind` and `detach` are inside the object phases,
and `ring` is inside `threat`):

| Scene | Logic | Soldiers | Vehicles | Structures | `threat` | of which `ring` | `pathfind` | `detach` | Triggers |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Unthinkable (ETOTAL) | 2.26 | 0.70 | 0.55 | 0.54 | 0.61 | 0.42 | 0.09 | 0.19 | 0.02 |
| Babel (EMIGDAL) | 2.70 | 0.55 | 0.58 | 0.89 | 0.64 | 0.52 | 0.17 | 0.24 | 0.11 |
| Gedo `coop_paradoxPVP` | 8.98 | 2.96 | 2.78 | 1.94 | 1.60 | 1.22 | 2.01 | 1.49 | 0.07 |
| Allied 23 "Withershins" (AWITHER), whole mission, frame limit on | 2.49 | 0.35 | 0.48 | 1.35 | 0.53 | 0.50 | 0.00 | 0.02 | 0.07 |

The Withershins row is the one finale played through so far: 81,000 game frames with no input at the default
zoom-out limit, where a draw took 0.74 ms and the game drew 591 pictures a second.

With the frame limit on (45 game frames a second) the game draws several pictures for each game frame. On
Unthinkable a draw then takes 1.63 ms and the game draws 279 pictures a second; while the view scrolls a draw takes
2.66 ms and the game draws 179. On `coop_paradoxPVP` the game drew 57 to 59 pictures a second, about 1.3 for each
game frame.

What these numbers say:

- On the headline scene logic and drawing cost the same, and they run one after the other. With the frame limit on
  the headline scene already draws more than 240 pictures a second while the view stands still.
- On the heavy scenes logic is the larger part: 71% of a frame on `coop_paradoxPVP`. Three systems make up 57% of
  its logic: path searches, target scans and the removal broadcast.
- Triggers cost 0.02 to 0.11 ms a frame on every scene we have.

## Ranking

| Rank | Rework | Expected gain | Work | State |
|---:|---|---|---|---|
| 1 | Profile-guided build | 7 to 22% more frames a second; logic 15 to 28% shorter | Days | Build options exist; release packages are plain builds |
| 2 | F: hot data arrays and indexes for logic | Logic 10 to 25% shorter, most on the heavy maps | One to two weeks for each index | Not started |
| 3 | C: simulate and draw in parallel | Headline without the frame limit from 207 to about 300 to 370 frames a second; draws no longer wait for a long game frame | Months, in stages that each pay | Not started |
| 4 | D: parallel deterministic simulation | Logic up to 20% shorter on path-heavy and scan-heavy maps | Path part: a decision. Scan part: weeks | Path searches built, off by default |
| 5 | A: GPU-resident scene | 8 to 10% on the headline without the frame limit; little with it | One to two weeks for the keys; months for terrain | Kept frames, kept draws inside a game frame and kept order are in; the rest dropped or open |
| 6 | B: batched voxels and GPU placement | Under 0.3 ms a draw | Days to a week | Batching is in; GPU placement dropped |
| 7 | E: event-driven triggers | At most 0.1 ms a frame | Weeks | Not worth building |

We do the profile-guided build first. Then we start F with the removal broadcast, and in parallel take the first
step of C, which is a check that costs little and finds real faults. The first three steps are:

1. Build a 64-bit profile-guided game from today's source, time it against the plain build on the five scenes above,
   and compare state hashes and a network game between the two.
2. Add the list of objects that target each object, in check mode only, and count on `coop_paradoxPVP` how many
   removal broadcast visits it would save.
3. Add the draw purity check, which compares the game state before and after each draw, and fix what it finds.

Two measurements cost one run each and decide later steps, so we take them with step 1: `ParallelPaths=yes` on
`coop_paradoxPVP` and the finales (rework D), and the parts of the 1.0 ms a scroll adds to a draw (rework A).

## Profile-guided and link-time build

**Where time goes.** This is a compiler change, so it applies to all processor time. On 2026-12-04 the 64-bit
profile-guided build ran against the plain 64-bit build at 218 against 194 frames a second on Unthinkable (+12%),
234 against 200 with `GpuVoxels=no` (+17%), 69 against 64 on Babel (+7%), and 21 to 22% faster on the three Gedo
maps. Logic fell by 15 to 28% and drawing hardly changed ([PERFORMANCE.md](PERFORMANCE.md#build-variants)).
Link-time optimisation alone gave 1 to 7% in the 32-bit build and is part of a profile-guided build.

**Design.** The CMake options `OPENTS_LTO`, `OPENTS_PGO` and `OPENTS_PGO_DATA` exist, and `scripts/pgo_build.ps1` runs
the instrumented build, the training and the optimised link ([BUILDING.md](BUILDING.md#whole-program-and-profile-guided-builds)).
The six training scenes are in `tests/pgo` and `menu-layout-fit.txt`. What is missing is the release path:

- A training list that matches the one we want: Unthinkable to frame 3,000 with `GpuVoxels` yes and no, the stock
  large battle, the late-game benchmark (path searches), Gedo `coop_paradox` to frame 2,500, a start from the menus
  into a stock skirmish, and one save and load. The link compiles functions the profile never saw for size, so the
  list must cover start-up, loading and the menus as well as the battles. The script's scenes cover part of it.
- The package script takes a switch that runs the three steps (instrumented build, training, optimised link) and
  packages the result.
- The release check runs the dev check and regress on the profile-guided `Game.exe`, since that is the file players
  get.

**Determinism and saves.** The profile-guided builds gave the plain build's state hashes in every run of 2026-12-04:
36 runs of the 32-bit pair, and every run of the 64-bit pair, including four scenes the profile had not seen. All
builds keep `/fp:precise`. Saves hold no code addresses. Each release repeats the proof: hashes of the plain and
profile-guided builds on Unthinkable, Babel and one Gedo map, and one network game between a plain and a
profile-guided copy.

**Risks.**

- A scene unlike the training set runs code optimised for size. Babel gained least for that reason. We widen the
  training list when a finale measures worse than the plain build.
- The profile must be recorded again after every source change, which adds about 20 minutes and two links to a
  release build. It needs Mental Omega and Gedo Edition on the build computer, so a cloud session cannot make it.
- A profile-guided build is harder to debug. The `.map` and `.pdb` of each release must be kept for crash reports.
- The figures are from before the voxel batching and the kept draws, so they must be measured again.

**First step.** Build the 64-bit profile-guided game from today's dev with the training list above. Time it against
the plain build in alternating runs on the five scenes of the first table and on Withershins. Compare the hash
lines, and play one network game between the two.

**Expected gain.** 7 to 22% more frames a second and 15 to 28% less logic time, from the 2026-12-04 runs. Drawing
has become cheaper since, so logic is a larger share of a frame and the gain should lie in the upper half.

## Rework F: hot data arrays and indexes for logic

**Where time goes.** Three costs in the logic are walks over lists of whole objects to find a few:

- The removal broadcast (`detach`): 1.49 ms a frame on `coop_paradoxPVP` (17% of logic), 0.19 to 0.24 ms on
  Unthinkable and Babel (8 to 9%). On the Gedo map most of it is cloaking: about 60,000 broadcasts in 8,000 frames,
  each a walk over about 8,000 holders ([PERFORMANCE.md](PERFORMANCE.md#game-logic-on-large-missions-december-2026)).
- The ring walk of a target scan: `ring` less the candidate evaluation is 0.28 ms on Unthinkable and 0.74 ms on
  `coop_paradoxPVP`, timers included. Temporary counters on 2026-12-04 gave 0.12 ms on Unthinkable and 0.40 ms on
  Gedo DYZ.
- Structures: 1.35 of 2.49 ms on Withershins, where target scans are only 0.53 ms. The rest is work every structure
  does each frame, 0.4 to 0.65 microseconds for a structure with no weapon. We have no split of that work by
  function; it must be measured before we design anything for it.

**Design.** Each part is an index that is rebuilt from the game state and never saved.

- *Targeter lists.* `TechnoClass::Assign_Target` and `Assign_Destination` (`techno.cpp`, `foot.cpp`) are the places
  a target or destination pointer is stored. Each techno gets a list of the technos that hold it as target or
  destination, kept in those two functions. A cloak broadcast in `Detach_This_From_All` (`tracker.cpp`) then visits
  the targeter list, sorted by the holder's place in `ObjectPtrTracker`, and the short lists of the other holder
  kinds (teams, tags, houses), in place of every holder. The sort keeps the visits in today's order.
- *Scan candidates in ring order.* `TechnoClass::Scan_Threats_Ring` (`techno.cpp`) takes the occupied cells of its
  square from `CellOccupancyBits` (`map.h`) a row at a time with bit scans, gives each the key (ring, place in the
  ring) and visits them in key order, running the after-ring stop test whenever the ring changes. The two cases that
  need every cell keep the walk: a computer house at a wall-destroying difficulty with nothing found yet, and
  locations with no cell. `scratch-agent/perf-logic-1204-notes.md` has the detail.
- *Structure upkeep.* After the measurement, the likely form is a compact array of the values the per-frame tests
  read (power state, timers due, flags), so that a structure with nothing due this frame costs one array read. This
  is the first hot path to move toward the entity-component shape of [DIRECTION.md](DIRECTION.md).

**Determinism and saves.** Every index is derived state: built after a load and after `Clear_Scenario`, as the
occupancy bits are (`Refresh_Cell_Occupancy`), and left out of the save and the sync hash. Each keeps the visit
order of the walk it replaces, so results, ties and random draws stay the same. Each gets a check switch that runs
the old walk beside it and logs a difference, as `OPENYR_DETACH_CHECK` and `OPENYR_OCCUPANCY_CHECK` do, and an
autotest that runs under the switch for good.

**Risks.**

- A pointer stored without `Assign_Target`, for example by a load, a copy or a direct assignment to `TarCom`, leaves
  a targeter list wrong, and a cloaked unit then stays targeted. The check switch must run over the whole regress
  suite before the list replaces the walk.
- A `Detach` that acts on more than the stored pointer (a team that re-forms, a house that picks a new enemy) must
  stay on the full walk. Each holder kind needs reading.
- The scan index gains at most the ring walk that is left, and the occupancy filter already took the larger part.

**First step.** Keep the targeter lists and, under `OPENYR_DETACH_CHECK=1`, compare for every cloak broadcast the
holders whose `Detach` changed anything with the holders the lists name. Log the count of visits the lists would
save. Run it on `coop_paradoxPVP`, Unthinkable, Babel and the regress suite. Nothing uses the lists yet, so the game
state cannot change.

**First step, 2026-12-06.** The lists exist under the check switch and cover full removals as well as cloak
broadcasts: each object lists the units, soldiers, aircraft, buildings, bullets and animations that point at it
through any member a `Detach` clears, not only targets and destinations
([PERFORMANCE.md](PERFORMANCE.md#referrer-lists)). On `coop_paradoxPVP` to frame 8,000 the walk made 293 million
visits to those kinds for 61,130 cloak broadcasts and 117 million for 49,187 removals; the lists name 13,316 and
7,984 holders. No holder that a visit changed was missing from a list there, on the ETOTAL intro, in a Mental Omega
skirmish or in the regress scripts played under the check. Nothing reads the lists in play.

What the second step still needs:

- The whole regress suite under `OPENYR_DETACH_CHECK=2`, with no missed, stale or unlisted line.
- The listed holders visited in tracker order, with the short holder list merged in by tracker place, so the visits
  keep today's order. A list is unsorted now.
- A list read once before the visits start: a `Detach` takes its holder off the list it is being visited from.
- The check cannot see a `Detach` that changes only another object. We found none in the `Detach` functions of the
  listed kinds and their managers; a new holder kind needs the same reading.
- The cost of keeping the lists with the check off is not measured: the lists are kept only under the check, in two
  hash tables. A list kept in the object, or indexed by heap ID, is the likely form for play.

**Second step, 2026-12-06.** The broadcast for an object visits the listed holders, the short holder list and the
object itself in tracker order, and the lists are always kept ([PERFORMANCE.md](PERFORMANCE.md#referrer-lists)). The
list is read again before each visit instead of once, because the walk also reaches a holder that a visit puts on
the list. `detach` fell from 2.2 ms a frame to 0.23 ms on `coop_paradoxPVP` (4.0 to 0.29 ms with other games running) and
from 0.16 to 0.02 ms on the ETOTAL intro, with the same state hashes; keeping the lists costs at most 0.05 and 0.023 ms a
frame there. `OPENYR_REFERRER_WALK=1` brings the walk back. Still open from the list above: the `Detach` that
changes only another object stays a reading, not a check. New: the short holder list is what `detach` now spends its
time on, and particle systems, waves, alpha shapes and factories could be listed too.

**Expected gain.** Removal broadcast: most of `detach`, so up to 17% of logic on `coop_paradoxPVP` and 8% on the
Mental Omega missions; the basis is the phase times above and the 2026-12-04 result that narrowing the broadcast for
bullets and particles took `detach` from 4.81 to 1.70 ms there. Scan index: 5 to 8% of logic, from the walk that
is left. Structure upkeep: unknown until measured; the bound on Withershins is the 0.8 ms that is not target scans.

## Rework C: simulate and draw in parallel

**Where time goes.** Logic and drawing run one after the other on the main thread (`Main_Loop` and `Sync_Delay` in
`mainloop.cpp`). Without the frame limit a frame costs their sum: 2.27 + 2.34 ms on the headline scene. With the
frame limit the draws fill the wait after each game frame, so nothing is drawn while a game frame runs. On
`coop_paradoxPVP` that is 9 ms in every 22, and the 32-bit build of 2026-12-04 had 370 game frames over 20 ms in
8,000 there. We have not measured why that map
draws only 1.3 pictures for each game frame when the time left would allow about three; that comes first.

**Design.** The game frame moves to a simulation thread. The main thread keeps the window, input, the recorder and
the bgfx calls, so the GPU code and `RenderThread` stay as they are. The draw reads a render scene in place of the
game objects.

- *Render scene* (new `code/renderscene.h/.cpp`). One render item for each object in the map layers: position and
  previous position, facings and previous facings, frame, type, owner colour, health, selection, cloak stage, tints
  and the other values `Draw_It` reads. `drawkey.cpp` already lists them for each class: the object's bytes less
  `Ignored_Of`, plus `Outside_Of`. The scene also holds what the interface reads from houses (credits, power, build
  progress), the cells the tile layer must redraw, and radar and shroud changes. This is the render component of
  [DIRECTION.md](DIRECTION.md).
- *Filling.* At the end of `LogicClass::AI` each object fills its item (`ObjectClass::Fill_Render`, new). The
  simulation thread writes the next scene, and the two threads swap scenes at one point of the frame.
- *Drawing.* `Tactical::Draw_Objects` and each class's `Draw_It`, `Draw_Pre_Render` and `Draw_Post_Render` read the
  item. Type classes stay shared, since they do not change during a mission.
- *What logic may not do off the main thread.* Sound, speech, sidebar and message changes go into a queue that the
  main thread applies at the swap. A map load, a save, a movie and the end of a mission stop the simulation thread
  and run on the main thread.

The stages, each mergeable alone:

1. **Pure draws.** Done for the game state (2026-12-06): the draw purity check below finds no value of the game
   state that a draw changes. Drawing still writes the redraw notes it keeps inside game objects, which are no
   longer saved or hashed, and the waterline row of a sinking object; stage 2 moves them into the render items.
2. **Render items on one thread**, class by class, starting with the four kinds the kept draws cover (soldiers,
   vehicles, animations, animating terrain). A check draws from the object and from the item and compares the
   two. Two passes whose items are equal give the same draw, so a draw can be kept across game frames; this delivers
   what is left of rework A. Started (2026-12-07): the scene, the check, terrain objects, animations and soldiers are
   done, vehicles and aircraft are not, see [Stage 2](#stage-2-render-items) below.
3. **The interface and the tile layer** read the scene.
4. **The thread.** `Logic.AI()` and `Queue_AI()` run on the simulation thread behind a setting, off by default.

**Determinism and saves.** The simulation thread runs the same code in the same order as today, and the draw side
reads only the scene, so the game state cannot depend on the draw. After stage 1 the purity check stays in regress
and guards this. Draw-side random numbers come only from `NonCriticalRandomNumber`; stage 1 also checks that the
game's generator stands still across a draw. Player input reaches the game as events through `Queue_AI`, as now. A
save runs with the simulation thread stopped. The scene is not saved; a load fills it before the first draw.

**Risks.**

- Size. Every `Draw_It` and the whole interface read game objects today. Stage 2 is weeks for the four kinds and
  months for all.
- A value missing from an item shows a stale or wrong picture. The compare of stage 2 must run in regress for good.
- Logic that touches the interface, sound or files from the simulation thread is a data race. Each such call needs
  finding; a debug build can assert the thread in those functions.
- Filling the scene costs time every game frame, also for players whose computer has no spare core. Estimate: 0.05
  to 0.2 ms for 3,000 to 8,000 objects. The lock-step mode must stay.
- Selection and orders act on what the player sees, which is up to one game frame older than the simulation. Today
  the same holds between two draws of one frame.

**Stage 1: the draw purity check.** `-DRAWPURECHECK=<interval>` on the command line,
`OPENYR_DRAW_PURE_CHECK=<interval>` in the environment, or the autotest step `drawpurecheck <interval>` frames every
draw (`GScreenClass::Render`), or every second one with 2 and so on, with two snapshots of the game state and
compares them (`code/drawpure.cpp`). A snapshot is the save stream of the whole game
(`Snapshot_Game_State`), without the values that follow the computer's clock and without the player's view, plus the
sync checksum of every object. The random generator is in the snapshot. A `DRAW_PURE` line names each object and
value a draw changed, with the source line that saves the value. `tests/autotest/draw-purity.txt` runs the check in
regress and expects no change.

What the check found drawing to write, and what we did:

| Value | Written by | Now |
| --- | --- | --- |
| `TechnoClass::SinkingYOffset`, the waterline row of a sinking object | `Calculate_Sinking_Offset`, at the first draw of the sinking object | Still saved, so a ship saved while sinking loads with the same waterline (`tests/autotest/sinking-row-load.txt`), and left out of the snapshot as part of the player's view. The row comes from the height of the ship's picture at its first sinking draw; stage 2 must work it out outside the draw before the thread of stage 4. |
| `TunnelLocomotionClass::IsUnderground` | `Z_Adjust`, when a draw saw the dig-in 40% done | Set by `Process_Digging_In` in the game frame. Nothing reads it. |
| `ObjectClass::IsToDisplay`, the redraw flag | Every `Render` clears it | Not saved, and out of the single-player sync checksum. |
| `BuildingClass::LastRenderRect`, `LastRenderCoord`, `LastRenderOffset` and `BuildingTypeClass::DrawRect` | `Get_Render_Rect` and `Get_Draw_Rect` keep their last answer | Not saved. |
| `CellClass::LastRedrawFrame`, `LastBridgeDrawFrame`, `LastBridgeDrawRect`, `LastBridgeDrawRedraws` | The tile and bridge draws, to skip a repeat | Not saved. |
| `CellClass::ShadowFrame`, `FogFrame`, the shroud and fog frames on the player's screen | `Draw_Shroud_And_Fog` | Not saved. Logic compares them only to decide a redraw. |
| `LocomotionClass::Dirty`, `ParticleClass::WasSaved` | Taking a snapshot, not a draw | A snapshot no longer changes them. |

The save revision rose by one for the values that left the save. The first draw after a load is a complete one and
sets them again.

The view is left out of the snapshot because it belongs to the main thread with the drawing: the map view
(`Tactical`), the radar (`RadarClass` and the radar events) and the credit tab (`TabClass` with its `CreditClass`).
Draws change it today: a draw empties the radar's pixel lists, steps the radar's opening animation and the event
marks by the clock, clears the map view's redraw flag and notes the last scroll position, and
`CreditClass::Graphic_Logic` plays the credit tick sound, speaks the mission timer reminders and sets
`FlasherTimer`. A reminder is therefore spoken only if a draw falls on the game frame the timer reaches the minute.
Stage 3 covers these.

Limits of the check:

- It sees a value only if a save holds it or an object's sync checksum covers it. The cell drawers
  (`CellClass::Init_Drawer`), the voxel and shape caches and the click list (`Tactical::Add_To_Selectables`) are in
  neither, and drawing fills them.
- It does not see logic reading the view. `DisplayClass::Uncover_Cell` and `Fog_Cell` read `ShadowFrame` and
  `FogFrame`, and `BuildingClass::Limbo` calls `Get_Render_Rect` and `Register_Dirty_Area`; each such read must go
  before the thread of stage 4.
- The values that left the save are still written by draws into objects the simulation owns, and logic writes some
  of them too: it sets the redraw flag and the shroud frames. Stage 2 must move them to the render items before
  stage 4.

Scenes checked with no `DRAW_PURE` line (2026-12-06):

- Unthinkable (ETOTAL) to frame 3,000 and Gedo `coop_paradoxPVP` to frame 2,500, with no input at the furthest zoom,
  at 1280x720 with `GpuRender=yes`, every 8th and every 16th draw.
- The campaign scripts `win-ra2-sov03` (19,758 frames), `win-ra2-sov07` (41,149 frames), `win-ra2-all04`, `win-all01`,
  `win-all02`, `win-all04`, `win-sov05` and `win-sov03-play`, every 8th draw.
- The Mental Omega soak skirmish `mo-soak-skirmish` for 10 minutes (72,529 frames), every 32nd draw.
- The autotests `aircraft-kirov-bomb` and `squid-grapple`, every 2nd draw, and `boris-airstrike-line`,
  `ares-wave-laser`, `gpu-voxel-still`, `destroyer-sink-cursor` and `save-mixed-units` (a save and a load), every draw.

### Stage 2: render items

**Done (2026-12-07).** The render scene exists, terrain objects, animations and the bodies of soldiers are drawn
from it, a fill leaves the items of unchanged terrain objects alone, and the render item check compares the two ways
of drawing in regress. Vehicles, aircraft and structures are still drawn from their game objects.

**The scene** (`code/renderscene.h`). A `RenderItem` names its object and holds the object's redraw request. Each
converted kind adds a struct with the values its draws read and a `RenderItemList` of them in `RenderScene`. An
object keeps the place of its item in `ObjectClass::RenderItem`, which is not saved. The item stays in that place
from fill to fill until the object is destroyed (`RenderScene_Forget`, called by `ObjectClass::~ObjectClass`) or
`Clear_Scenario` drops every item (`RenderScene_Reset`).

- *Filling.* `RenderScene_Fill` runs in `Main_Loop` after `Queue_AI`, because the orders of a frame change objects
  after `Logic.AI`. It visits every object of a converted kind, on the map or not, gives a new object its item,
  and fills the items of the objects that changed (below). The fill takes the object's redraw request
  (`IsToDisplay`) into the item and clears it on the object, so drawing no longer writes that flag for a converted
  kind.
- *Outside the fill.* The start of each game frame calls `RenderScene_Invalidate`, and `RenderScene_Prepare_Draw`,
  called by `GScreenClass::Render` before the draw purity scope, fills the scene again when it was invalidated or
  reset or when the frame count is not one past the fill's. A scenario start, a load, a draw made while a game
  frame runs and the frames that end a mission are covered this way. Anything else that changes a converted object
  between the fill and a draw shows one game frame late, and the check reports it as a stale item.
- *The switch.* `[Video] RenderItems=yes`, the default, fills the scene and draws the converted kinds from it;
  `no` leaves the scene empty and draws from the objects. The map editor always draws from the objects.

**Which items a fill fills.** A fill fills the item of an object when one of these holds, and otherwise only
clears the item's redraw request:

- The object is new to the scene, or it asked for a redraw.
- `ObjectClass::IsRenderChanged` is set. `Render_Changed()` sets it, and `Mark`, `Mark_For_Redraw`, `Limbo`,
  `Unlimbo`, `Delete_Me` and the height setters call that. A class calls it wherever else it changes a value its
  draws read: `TerrainClass` does after damage and when it starts to crumble. The flag is not saved and is left
  out of the draw key.
- The class says so in its own `Needs_Render_Fill()`, for values that change with no such call. An animating
  terrain object is filled on every game frame, because its stage moves in `AI` and the player's fog over it
  changes outside it. An animation on the map is filled on every game frame too: its place, light, fog and tint
  come from the object it is attached to, its cell and its building. Setting the flag in `AnimClass::AI` was not
  enough: `LogicClass::AI` skips the object that follows one which leaves the logic list during its own `AI`, so
  an attached muzzle flash was drawn where its tank stood one frame before, on 11 draws of the Unthinkable intro.
  The check found that.
- The light or the drawer of any map cell changed since the last fill (`RenderScene_Cells_Relit`); the fill then
  fills every item. `CellClass::Init_Drawer` reports it when it changes the cell's drawer or light, and
  `DisplayClass::Update_Cell_Colors` after it relights the map. A light source that relights cells and every step
  of an ambient fade are such changes, so those game frames fill every item; marking only the objects on the relit
  cells is the next refinement if the larger kinds need it.

An object that changes a drawn value without a report keeps a stale item, which the check names as such. We tried
it by taking the report of an animating terrain object out: `render-items-terrain.txt` then logged
`RENDER_ITEM DIFFERENCE ... Terrain TIBTRE02 ...: 2 calls from the object, 0 from the item; the item is stale` and
3,673 draws that differed, all of them from a stale item.

**What a kind needs.** A struct of plain values; a `Fill_Render(item)` member that copies them from the object; and
its draws as static member functions that take the item, so that they cannot read the object. Pointers to type
classes and to drawers are copied as they are, since types do not change during a mission. Values that follow the
view stay out of the item and are worked out by the draw: the screen position, the screen rectangle, and the light
level of a deferred fade (below). Each place that draws the kind asks the scene for the object's item, hands both
ways of drawing to `RenderCheck_Compare`, and draws from the item when there is one.

**The render item check** (`code/rendercheck.h`). The autotest step `renderitemcheck 1`, or
`OPENYR_RENDER_ITEM_CHECK=1` in the environment, makes each step of a draw pass for a converted object twice with
nothing drawn, from the object and from the item, and compares the `Draw_Shape` calls of the two argument by
argument. When they differ it fills a fresh item from the object and draws from that: equal calls mean the scene's
item was stale, and unequal calls mean the item or its draw lacks a value. A `RENDER_ITEM DIFFERENCE` line is
logged once for each kind of object, pass and cause, and `renderitemcheck 0` logs
`RENDER_ITEM checked yes, draws that differed <n>, of them from a stale item <n>`, then a `RENDER_SCENE kind` line for
each kind with the steps it compared, those that drew and those that differed. The check fills the scene even
with `RenderItems=no`. `tests/autotest/render-items-terrain.txt`, `render-items-anims.txt` and `render-items-infantry.txt` run it in
regress and expect no difference.

The check compares `Draw_Shape` calls and not the blits the GPU map pass records, because static terrain is drawn
into the tile layer, which that pass does not record, and because the check must also run with `GpuRender=no`.
For animations it also compares the emissive strength each call is drawn with (`EmissiveDrawScope`) and the glows
a RING1 animation queues with `Ring_Glow_Add`. A kind that draws voxels, lines or text needs those calls gathered
too, or a compare of the recorded blits for its draws in the object pass.

**Terrain objects** are the first kind because their draw reads the least: one picture and its shadow, with no
owner, no colour remap, no hooks before or after the body, and no other object. An animation's draw reads many
more values, among them its owner object and a building's tint. `TerrainRenderItem` holds the
type, the place on the map and in map pixels, the height, the frame, the cell's drawer and brightness, and whether
the object animates, is placed, is active, and is under the player's fog. `TerrainClass::Render_Item`, `Draw_Item`
and `Item_Render_Rect` draw from it in both passes that draw terrain: the tile layer for static terrain
(`Tactical::Draw_Terrain`) and the object pass for animating terrain (`Tactical::Draw_Objects`).

What the terrain draws still read outside the item:

- The type, the view (`TacticalMap`, `TacticalRect`), `DrawShapeShadows`, `MainWindow` and the palette drawer of a
  type with `Palette=`, which the draw makes on first use.
- The frozen light level of a deferred ambient fade (`layerfade.h`). While a fade is deferred the tile layer draws
  with the cells relit to the level its picture has, so the item also holds the cell's light without the ambient
  part and the cell's scale, and `Draw_Item` works the brightness out for `LayerFade_Frozen_Ambient()` as
  `CellClass::Recalc_Light` does. The check found this case: without it, trees in a strip scrolled into view
  during a fade were drawn 200 brightness units too dark.
- The object pass still walks `DisplayClass::Layer`, and reads each object's kind and item place from the object.
  The scene needs the layer order of its own before the walk can go.
- The draw key scope (`GpuDrawObjectScope`) still compares the object's bytes to keep an animating terrain
  object's draw between passes of one game frame. A static terrain object keeps its empty entry in the post-render
  list, so the draw key counts are as before.
- The map editor's draw (`Editor_Draw_It`) and the fog layer's copies of terrain objects (`fog.cpp`) are not
  converted. The fog layer's copies hold their own values already.

**Animations** (`AnimClass`). `AnimRenderItem` holds the type; the place and height with those of the object
the animation is attached to added; the height above the ground of a bouncing animation; the pixel offset of an
attached effect; the stage, the rate and the frames played; the shape flags, the depth adjustment and the fade
level its building gives it; the drawer `Draw_Converter` picks and the light `Draw_Brightness` picks, both worked
out by the fill; the emissive strength; and whether the animation waits for its delay, is in limbo, is hidden, is
held back by the fog, is under a temporal beam, bounces or falls. `AnimClass::Render_Item` and `Draw_Item` draw
from it in the object pass (`Tactical::Draw_Objects`).

What the animation draws still read outside the item:

- The type, the view, `Options.DetailLevel`, the frame rate that turns detailed animations off, `Rule->IsRing1Glow`,
  the depth buffer and whether emissive masks are kept.
- The object pass still walks `DisplayClass::Layer`, and the draw key scope still compares the animation's bytes.
- `BuildingClass::Draw_Voxel_Barrel_With_Anim` draws the turret animation of a structure from the animation,
  between the two halves of the barrel, and makes it visible for that draw. It goes with the structures.
- The fill makes drawers the draw made before: the drawer of a cell animation's cell, a custom palette's drawer
  and the tinted drawer of a structure under the Iron Curtain.
- An animation takes no part in the blend between two game frames (`Render_Blend_Offset`), with or without the
  item: `RenderPrevCoord` is kept only for units, soldiers, aircraft and bullets. An animation attached to a
  moving unit is drawn at the unit's place of the current game frame while the unit is drawn part way back.

`tests/autotest/render-items-anims.txt` covers looping structure animations, animations attached to a standing
and a moving tank, a translucent animation, free explosions, fires on a damaged structure, the Iron Curtain,
debris, soldiers dying, an ambient fade, a scroll, two zooms and a save and load. The stock skirmish map has no
animation that belongs to a cell and no vein, so those two branches of `Draw_Converter` and `Draw_Brightness` are
not played by a test.

**Results of the first run** (2026-12-07, other games were running on the computer, so the times are provisional):

- The sim hashes of the Unthinkable (ETOTAL) intro to frame 3,000 are the same with `RenderItems=yes` and `no`
  (4K view at the furthest zoom, `GpuRender=yes`, `GpuVoxels=yes`, two runs each).
- The render item check finds no difference on that intro (1280x720, 3,300 compared steps that drew) and in
  `render-items-terrain.txt` (12,496), and the draw purity check on every 8th draw of the intro
  logs no `DRAW_PURE` line.
- The fill takes 0.002 ms a game frame on Unthinkable, which has 17 terrain objects (1.8 and 2.1 microseconds in
  two runs), and 0.009 ms on the stock map XMP08T2 with 249 (37 nanoseconds an item). The Perf lines give it as
  the `scene` phase. The autotest step `renderscene` logs the fills, their total time and the item count.

**Results with animations and the skipping fill** (2026-12-07, later the same day; other agents' builds and
games were running, so the times are provisional):

- The sim hashes of the Unthinkable (ETOTAL) intro to frame 3,000 are the same with `RenderItems=yes` and `no`
  (4K view at the furthest zoom a player can reach, `GpuRender=yes`, `GpuVoxels=yes`, two runs each), and the same
  as in the first run.
- The render item check finds no difference on that intro (1280x720, 385,902 compared steps that drew), in
  `render-items-terrain.txt` (15,396) and in `render-items-anims.txt` (270,370). The draw purity check on every
  8th draw of the intro logs no `DRAW_PURE` line.
- The fill takes 0.048 and 0.050 ms a game frame on Unthinkable in two runs, between frames 200 and 3,000. The
  scene holds 17 terrain objects there and 868 and 791 animations at the two frames, and a fill fills 1,112 items
  on average, nearly all of them animations: 43 to 45 nanoseconds an item. The terrain items were left alone on
  about a quarter of their visits; we have not separated relit game frames from animating terrain there. The game frames 200 to 3,000 took 11.1 to 11.5 seconds with
  `RenderItems=yes` and 11.1 to 11.2 with `no`.
- On the stock map XMP08T2 with 249 terrain objects a fill took 0.00075 ms before animations were converted, 3
  nanoseconds an item against 37 without the skip, and filled 2 items a game frame.

**Results with soldiers** (2026-12-07, other agents' builds and games were running, so the times are provisional):

- The sim hashes of the Unthinkable (ETOTAL) intro to frame 3,000 are the same with `RenderItems=yes` and `no`
  (6FE6D8A5 at frame 3,000; 4K view at the furthest zoom, `GpuRender=yes`, `GpuVoxels=yes`, two runs each, and
  `GpuRender=no` once), and the same as before soldiers were converted. On a busy skirmish (`XMP29U2`, 80 soldiers
  and 40 tanks hunting each other, 1,500 frames) the hashes are the same with `yes` and `no`, with `GpuRender` on and off.
- The render item check finds no difference. Unthinkable (1280x720, 3,000 frames): 1,900,782 compared steps of
  soldiers of which 251,163 drew, 0 differing, with `GpuRender=yes` and `no`. The busy skirmish: 101,759 soldier steps,
  all drawing, 0 differing, with `GpuRender` on and off. `render-items-infantry.txt`: 27,989 soldier steps, 0 differing.
  The draw purity check on every 8th draw of Unthinkable logs no `DRAW_PURE` line. We checked that the check sees a
  fault: with 1 added to the item's brightness it logged a difference on all 113,596 soldier draws of the test.
- The fill takes 0.40 to 0.42 ms a game frame on Unthinkable with 761 to 804 soldiers and 791 to 868 animations
  (0.048 ms before soldiers), about 450 nanoseconds for each soldier. The Perf lines give it as the `scene` phase.
  Of a soldier's fill, 70 percent is `Get_Z_Adjust`. The game frames ran at 150 and 147 a second with `yes` and 147 and 89
  (a disturbed run) with `no`: the draw of objects fell by 0.14 ms (0.96 to 0.82), which pays about a third of the
  fill, so the fill is a net cost at one draw for each game frame. By these numbers it would pay for itself from about
  three draws for each game frame, where the render frame rate is well above the game's; we have not measured that.

**Results with the kept depth adjustment** (2026-12-07; no other game was running, three runs of each setting on Unthinkable,
4K, `GpuRender=yes`):

- `InfantryClass::Cached_Z_Adjust` keeps a soldier's depth adjustment in its item and works it out again only when the
  soldier's cell, cell of placement, facing (eight directions) or bridge flag changed, or `RenderScene_Terrain_Changed()`
  was called. The height and the locomotion's own adjustment are added at each fill, so a soldier walking a slope keeps
  its value. A soldier standing on a ramp is always worked out again, because the overlays beside a ramp
  are not tracked. Over frames 200 to 3,000 of Unthinkable 1,882,666 fills kept the value and 19,321 worked it out (`RENDER_SCENE` line).
- `RenderScene_Terrain_Changed()` is called wherever a cell's tile, sub-tile, height, ramp, tunnel or bridge state
  can change: `Recalc_Attributes` (when one of those changed), the bridge flag setter, the map's bridge repair, ice and
  map reading routines, tile marking, tube changes, the vein and terrain deform tools and the autotest height step.
  Calls from the footstep routine (`Crack_Ice`, which runs for every step on any theater) and from each shadow-caster recalculation made every soldier work it out again in
  31 percent of the fills, so both now call it only when something changed.
- The fill takes 0.14 to 0.19 ms a game frame (0.146, 0.165, 0.210; the scene phase), against 0.40 to 0.42 ms before the cache. A full `Get_Z_Adjust` costs about 200 ns; a kept one costs a few
  nanoseconds. The other work of a soldier's fill is about 190 ns: its place, light, shape file, drawer and visual character.
- Game frames a second with `RenderItems=yes`: 163, 212, 193; with `no`: 199, 202, 186. The object draw
  takes 0.58 to 0.76 ms with `yes` and 0.69 to 0.74 with `no`. The fill is about what the draw saves at one draw
  for each game frame, so the soldiers are break-even there; more draws for each game frame make it a gain.
- The sim hash at frame 3,000 is 6FE6D8A5 with `yes` and `no`, the busy skirmish hash at frame 1,500 is 695C21E6, as before.
  The render item check finds 0 differing draws on Unthinkable (1280x720, `GpuRender` on and off) and on the busy
  skirmish (`GpuRender` on and off).
- A soldier is still filled on every game frame. A stationary soldier cannot be skipped yet, since its light, fog,
  drawer and cloak come from cells, houses and the player that do not report a change.

**Soldiers** (`InfantryClass`). `InfantryRenderItem` holds the type; the place and the place a game frame before;
the fog, tube, transport, height and ion blast flags; the shape file (a disguise or a web changes it) and the
depth adjustment of the soldier's cell; the brightness after a flash, the Iron Curtain and a tint; the visual
character of the cloak, whether the cloaking device is part way, whether a warp holds the soldier, and the drawer
that the house colour, a tint and a disguise choose; the parachute's frame, shadow offset and brightness; and what
picks the picture's frame: the sequence, its stage, a copy of the facing and, for a jump jet that keeps its target
in view, the direction to it. `InfantryClass::Render_Item` and `Draw_Item` draw the body, its blob shadow and the
parachute from it in the object pass (`Tactical::Draw_Objects`). A soldier is filled on every game frame while it is
on the map (`Needs_Render_Fill`): its light, drawer, fog and cloak come from cells, houses and the player, none of
which report a change to the soldier.

The draw reads two values that move with the clock and not with the game frame, so the item holds what they are
worked out from. The facing is a copy of the soldier's `FacingClass`, which reads part way back toward the
previous game frame while a draw falls between two (`Shape_Number_Of`). The place between two game frames comes
from the two places the item holds (`ObjectClass::Render_Blend_Offset_Between`, which the object's own
`Render_Blend_Offset` now calls too). The depth adjustment (`Get_Z_Adjust`) reads the facing as it stands at the fill,
where the draw before read it part way through a turn; the check found no draw that this changes.

The code the body draw shares with `Techno_Draw_Object` moved into `TechnoClass::Visual_Shape_Flags`,
`Draw_Shape_And_Shadow`, `Shape_Drawer` and `Drawn_Brightness`, so that the two ways of drawing cannot drift apart
and vehicles and aircraft can use them. `Tactical::Add_To_Selectables` ignores a call made while the check
gathers calls, so that a soldier is listed once.

What the soldier draws still read outside the item:

- The type, the view (`TacticalMap`, `TacticalRect`), `DrawShapeShadows`, and the two shape files `INFSHDW.SHP` and
  `POD.SHP`.
- The draws after the body: `Draw_Pre_Render`, which a soldier has no use for, and `Draw_Post_Render` (the insignia,
  the bomb icon, the selection brackets, the health bar, the pips, the group number, the talk bubble). They read the
  soldier, as the object pass lists the soldier for them, and the check does not compare them. They draw lines,
  text and the shield's bar as well as shapes, and read the selection, the pointer and the house's state; they are the
  next piece of this kind.
- The object pass still walks `DisplayClass::Layer`, and the draw key scope still compares the soldier's bytes.
- The click list takes the soldier from the item's owner pointer.
- Soldiers inside structures and transports are filled only when they change, and are not drawn.

`tests/autotest/render-items-infantry.txt` (with `.ini`) covers standing, walking and turning GIs with the render frame
rate on, a flash, the Iron Curtain, a cloaking soldier of the player's and of the computer's (the overlay makes the
Navy SEAL and the Conscript cloak), a computer spy disguised as a GI, a Rocketeer in flight, a Chrono Legionnaire
warping, a paradrop that falls and lands with a save and load in the air, soldiers hit, killed and dying, an ambient
fade, a scroll and two zooms. The stock skirmish map has no tube, no web and no bridge under a soldier, so those
branches of the fill are not played by a test.

**Vehicles and aircraft: not converted.** They are the blocker of this stage. A vehicle's draw reads much more
than the values of its object:

- The locomotor builds the voxel's matrices, keys and depth adjustment (`Draw_Matrix`, `Shadow_Matrix`, `Draw_Key`,
  `Shadow_Key`, `Z_Adjust` and `Z_Gradient` of each locomotor class) from its own state and from the facings part way
  between two game frames. An item needs all of that, or the locomotors need draw functions that take an item.
- A turreted vehicle is composed on a scratch surface and blitted from there, with a cache of finished pictures,
  and the draw writes state into the vehicle (`UnitCompositeDirtyRect`, `IsCompositingToEightBitSurface`, the
  swapped `Class` of a harvester that unloads or crosses water).
- The GPU voxel path takes the matrices and keys as parts of its own, and the render item check gathers only
  `Draw_Shape` calls. Vehicles need the voxel and composite calls gathered too, with and without `GpuRender`.
- A shape vehicle, the Mirage Tank's terrain look, the gather sparkles, the flag, and the targeting laser each add
  reads.

None of this is hard to see, but each part is a piece of work the size of the animation kind or larger, and doing it
half would leave a draw that reads the object under a name that says it does not. The next piece is the locomotor
interface, then the voxel call capture, then the unit.

**Open for the later stages.**

- A soldier is filled on every game frame, and the fill costs about 450 nanoseconds a soldier on Unthinkable. Most
  of it is `Get_Z_Adjust`, which looks at the cells around the soldier. Skipping it for a soldier that stands in
  one cell with the same facing needs the fill to know when the cells around change (a bridge, a wall, a ramp), and
  no common place reports that.
- A fill still visits every object to read its flags. At 3 nanoseconds an object that is 0.024 ms for 8,000; a
  list of the changed objects would remove the visit.
- An animation on the map is filled on every game frame, 0.05 ms on Unthinkable. To skip an animation that stands
  still, the fill must know when the object it is attached to, its cell's fog and its building's tint change.
- A game frame that relights any cell fills every item.
- There is one scene. Stage 4 needs two and the swap.
- `Process_Deferred_Deletion` runs after the fill and after the draws of `Sync_Delay`. With the thread it must run
  before the swap.
- An item holds the cell's drawer by pointer, and the game frees a drawer when no cell uses it. On one thread the
  fill always precedes the draw; stage 4 must keep a drawer alive while a scene names it.
- `TerrainClass::Fill_Render` makes the cell's drawer when the cell has none, which the draw did before.

**Next kinds**, in this order:

1. The draw key on the item: `DrawKey_Begin_Object` compares the item in place of the object's bytes, and a draw
   is kept across game frames while the item and the view are equal.
2. Soldiers, then vehicles and aircraft, whose items need the facings before and after, the locomotor's matrices
   and the indicators of `Draw_Post_Render`. Their check needs the voxel, line and text calls. Their place moves
   in the locomotors with no call to `Mark`, so each needs its `Needs_Render_Fill()` or a report where the place
   changes, and an object skipped by `LogicClass::AI` for a frame must still be filled when others changed it.
3. Bullets, particles, voxel animations, waves and structures, then the layer order in the scene.

**Expected gain.** Without the frame limit a frame costs the larger of the two parts plus the fill: about 2.7 to 3.3
ms on the headline scene against 4.8 ms, so 300 to 370 frames a second against 207 (estimate from the phase times).
With the frame limit the count of draws on a quiet scene does not rise, but draws go on while a long game frame
runs; on `coop_paradoxPVP` the bound is one draw every 3.7 ms, about 270 a second against 57 to 59 (estimate; the
unexplained low count must be understood first). Stage 2 alone gives the across-frame kept draws: see rework A.

## Rework D: parallel deterministic simulation

**Where time goes.** Path searches are 2.01 ms of 8.98 on `coop_paradoxPVP` (22%), 2.2 ms of 4.5 in the late-game
benchmark, and under 0.2 ms on the Mental Omega missions measured. Target scans are 0.6 ms on the Mental
Omega missions (24 to 27%) and 1.6 ms on `coop_paradoxPVP` (18%).

**Design.**

- *Path searches.* `ParallelPaths=yes` (`pathahead.cpp`) is built and checked: in the late-game benchmark path time
  fell from 3.00 to 1.30 ms a frame. It is off by default because the paths differ from the original game's, and it
  is a rule of the match ([PERFORMANCE.md](PERFORMANCE.md#parallel-path-searches)). The open point is a decision:
  whether campaign and skirmish games started from the menus use it by default.
- *Target scans ahead.* The same pattern for `TechnoClass::Greatest_Threat`: before the object loop of
  `LogicClass::AI`, the scans that objects will ask for in this frame are run on several threads against the state
  at the start of the frame, and an object takes its result when it asks with the same inputs. A scan that meets a
  candidate needing a disguise roll stops and is left to the object's turn, because the roll draws from the game's
  generator. The results depend on the game state alone, never on the thread count.
- We do not plan to run the object loop itself on several threads. Each object's turn reads what the objects before
  it wrote.

**Determinism and saves.** A scan run ahead sees the state at the start of the frame, where today's scan sees what
earlier objects did in the same frame. So it is a match rule, as `ParallelPaths` is: every player uses the same
value, the value is stored in the save, and multiplayer keeps it off until a network test passes. We found no cheap
exact test that a result is still valid at the object's turn: `Target_Threat` reads too much of other objects. A
check switch repeats every batch on one thread and compares, as `OPENYR_PATH_AHEAD_CHECK` does.

**Risks.**

- Results differ from dev with the rule on, so regress expected logs hold only with it off, and campaign balance can
  shift in small ways (a defence fires one frame later at a unit that moved into range in the same frame).
- Predicting which objects will scan in a frame needs a read-only copy of each mission's scan timing. A wrong
  prediction costs time only.
- The scan functions are `const`, but they clear stale occupancy bits and use caches. Each write must move out of
  the parallel part.

**First step.** Time `ParallelPaths=yes` against `no` on `coop_paradoxPVP`, DYZ and Withershins. For scans, add a
counting mode only: at the start of each frame run every scan that the frame will make, with the random generator
put back, and count how many give the same target as the real scan later in the frame. That number says how much
the rule would change the game before we build anything.

**Expected gain.** Paths: about half of `pathfind`, from the late-game benchmark, so about 1 ms of 9 on
`coop_paradoxPVP` and nothing on Unthinkable. Scans: on 8 threads perhaps two thirds of `threat` (estimate), which is
0.4 ms on Unthinkable and 1.0 ms on `coop_paradoxPVP`, less what rework F's scan index takes first.

## Rework A: GPU-resident scene

**Done and dropped** ([GPU_MAP.md](GPU_MAP.md)). Kept frames (`GpuKeptFrames`), kept draws inside one game frame
(`GpuKeptDraws`) and the kept blit order are in dev. With the frame limit on they took a draw on Unthinkable from
2.07 to 1.63 ms and the pictures a second from 223 to 279; without the frame limit nothing changed, because a draw
is kept only between passes of one game frame. Not built, with the reason:

| Stage | Reason |
|---|---|
| Persistent quad buffer | Filling the vertices costs about 0.02 ms a pass, half of what ordering the blits cost. |
| A2, still buildings and trees as GPU objects | The tile layer costs 0.01 ms a draw standing still. The gain is bounded by the scroll cost and the redraw hitches. |
| A4, terrain on the GPU | The same bound, against a rewrite of the layer that `GpuRender=no` and every fallback need. |

**Where time goes now.** Without the frame limit the object walk is 1.01 ms of a 2.34 ms draw on the headline
scene. A scroll at the 3840x2160 view adds about 1.0 ms to a draw (1.63 to 2.66 ms), of which the tile layer is 0.36
to 0.42 ms and the walk about 0.2 ms; the rest is not split yet. The measured scroll moved the view once a game
frame, so its draws were still kept. A scroll that moves the view at every draw would keep none, and we have not
measured which of the two a player's scroll does.

**Design for what is left.**

- *Draws kept across game frames.* The draw key check shows that 84% of the drawn objects on Unthinkable record the
  same blits as in the pass before, and the key of object bytes finds 65% (Babel 56% and 25%, `coop_paradoxPVP` 72%
  and 52%). The members that change while the picture stays are animation stage timers, the mission timer and
  `StunDuration`. We get the narrower key from the render items of rework C stage 2: an item holds only what the
  draw reads. The keeping itself (`Keep_Draw`, `Add_Kept_Draw` in `gpudraw.cpp`, `drawkey.cpp`) stays as built.
- *Scrolling.* Measure first. If a player's scroll moves the view at every draw, a kept draw must be placed at a new
  origin. A blit's depth is rounded to the depth gradient's step (`RLE_Blit`, `blit.cpp`), so each kept blit would
  keep its raw depth and gradient and round again, and a blit clipped at the view's edge is drawn fresh.
- A2 and A4 stay dropped unless the scroll measurement shows the tile layer as the larger part of the 1.0 ms.

**Determinism and saves.** Nothing here writes game state. The keys read it; the purity check of rework C guards
that.

**Risks.** A value missing from a key shows a stale object until it next changes. `keptdrawcheck` and
`drawkeycheck` stay in regress, and the known missing inputs (radio contact, docked spawns, cargo, running tint
timers) must be in the item or their objects left out.

**First step.** One capped Unthinkable run with a hand-held style scroll script that moves the view at every draw,
reading `gpu kept draws`, `gpu moved draws` and the draw phases, plus temporary timers that split the remaining 0.4
ms of the scroll cost.

**Expected gain.** Across game frames: at most 84% of the walk for drawn objects, and the walk also visits objects
out of view, so about 0.4 to 0.5 ms of the 4.8 ms headline frame, 8 to 10% more frames a second without the frame
limit (estimate from the kept-draw result inside a frame, 0.99 to 0.62 ms). With the frame limit one draw in six is
the first of its game frame, so the gain is about 4% of draw time. Scrolling: up to 1.0 ms a draw while the view
moves, if every part of it can be removed.

## Rework B: batched voxels and GPU placement

**Done and dropped.** Voxel blits that follow each other share draw calls (`GpuVoxelBatching`): 409 to 90 voxel
draws a pass on Unthinkable. On a quiet computer the present fell from about 0.89 to 0.83 ms; under load the gain
was larger. Placement in the vertex shader (B2) is dropped: with position blending on, the draws that moved while
all else stayed were 0.2% of the kept draws on Unthinkable and 5% on Babel, and none without blending.

**Where time goes now.** The present is 0.78 ms on the headline scene and 1.13 ms on `coop_paradoxPVP`. On Babel
and the Gedo map `GpuVoxel_Submit` (`gpumapvoxel.cpp`) was 35 to 43% of the submit before batching, because turning
vehicles make new visible sets every pass. With `GpuVoxels=no`, the default, the cost is the software voxel
renderer instead, about 0.3 ms a draw in the 64-bit build. Both must be measured again on the current build.

**Design for what is left.** We have none to propose before the measurement. Visible sets are already kept by
layer and projection (`Use_Visible_Set` in `gpumapvoxel.cpp`), and the walk they are cut from is kept by model, so
a vehicle that returns to a facing finds its set. What can still cost is a layer that has not rested at a
projection long enough to get a set and draws its whole walk, and the making of sets for projections not seen
before. If the count shows the first, the change is to make a set sooner for a model with few voxels; if the second,
to make the sets of a model's 32 facings ahead, a few a pass.

**Determinism and saves.** Draw side only. `gpubatchcheck` and `tests/autotest/gpu-voxel-compare.txt` cover the
picture.

**Risks.** Memory: sets made ahead take room in the model texture, which is emptied when it fills, and every set is
then made again.

**First step.** Count a pass's layers drawn from a set, layers drawn as a whole walk and sets made, and time
`GpuVoxel_Submit`, on Babel and `coop_paradoxPVP` in the current build.

**Expected gain.** Under 0.3 ms a draw on the turning-heavy scenes (estimate: a third of a present of about 1 ms),
nothing on the headline scene.

## Rework E: event-driven triggers

**Where time goes.** `Process_Logic_Triggers` (`logic.cpp`) takes 0.02 ms a frame on Unthinkable, 0.10 to 0.11 ms on
Babel with its 2,966 triggers, 0.06 to 0.07 ms on `coop_paradoxPVP` and 0.07 ms over the whole of Withershins. The
slow trigger frames are single frames in which many actions run at once (130 ms in the first second of Babel, 12.5
ms worst on Withershins); polling less often would not shorten them.

**Design, if a map ever needs it.** `TagClass` keeps the earliest frame at which one of its time events can spring,
and `Process_Logic_Triggers` skips a tag before that frame unless one of the scenario flags (crate, global, ambient
light, mission timer) is set. The loop still runs over `LogicTags` in order, so tags spring in today's order.

**Determinism and saves.** The earliest frame is derived from the events' timers and rebuilt after a load. A check
switch would spring every skipped tag on a copy of its timers and log one that would have sprung.

**Risks.** `TEVENT_RANDOM_TIME` draws a random number when its timer is set, so the skip must not move that draw.

**First step.** None now. When the remaining finales are timed, read the `triggers` phase of each; we take this up
only if one shows more than 10% of logic there.

**Expected gain.** At most 0.1 ms a frame on the scenes measured, 4% of logic on Babel.

## Measurements still missing

- The profile-guided 64-bit build on today's source (step 1).
- The other seven finales as whole missions: Allied 24 "Hamartia" (AHAMARTIA), Soviet 23 "Fatal Impact" (SFATAL),
  Soviet 24 "Death's Hand" (SHAND), Epsilon 23 "Reality Check" (EREALITY), Epsilon 24 "Babel" (EMIGDAL), Foehn
  Origins 5 "Vanishing Point" (FPOINT) and Foehn Origins 6 "The Remnant" (FREMNANT). Only Withershins is done.
- Why `coop_paradoxPVP` draws 1.3 pictures for each game frame with the frame limit on.
- Structure upkeep by function on Withershins and Gedo DYZ.
- `ParallelPaths=yes` on the heavy maps.
- The split of the scroll cost, and whether a player's scroll moves the view at every draw.
- Which Gedo map is the heaviest. The 8,000-frame sweep of 2026-12-04 has `coop_paradoxPVP` as the slowest (362 s),
  then `coop_awither` (314 s) and DYZ (283 s); Gedo names one map as the heaviest, and we should time that one too.
