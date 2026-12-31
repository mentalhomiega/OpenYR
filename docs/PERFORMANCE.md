# Performance timing

`[Options] PerfLog=yes` in `RA2MD.INI`, or the `perflog 1` autotest step, makes the game write
timing and count lines to the debug log once a second. They show where a game frame, a draw and a
present spend their time. The [performance overlay](#performance-overlay) shows the same timings on
screen. The code is in `code/perfstat.h` and `code/perfstat.cpp`.

The measurements further down name `SoftShadows`, `Bloom`, `Shockwaves` and `CloudShadows`. We removed those GPU effects on 2026-11-20 ([GPU_MAP.md](GPU_MAP.md#settings)), so the keys no longer exist. The runs stay as the record of their time.

The sections from Texture updates on describe what each performance change does now and keep the figures that show its size. Each figure is as measured on the date and scene given, and later builds are not re-measured: [PERF_REWORKS.md](PERF_REWORKS.md#where-a-frame-goes-now) has the current split of a frame. Run-by-run tables of finished changes are left out; the git history of this file holds them. A key or script a record names can be one that no longer exists.

## Recording

Recording is off by default. It runs while the Perf lines or the performance overlay are on. While
it is off, each timed scope costs one flag test. Turning recording on clears the counts and the
overlay's history and starts a new second; turning the Perf lines on while the overlay already
records starts a new second of lines and keeps the history. Turning recording off stops the lines;
the timers it had started finish without a sample. The overlay alone writes no Perf lines.

The three kinds of sample:

| Kind | One sample is | Phases |
|---|---|---|
| Frame | One game frame, from `Main_Loop` after `Sync_Delay` | `frame.*`: logic, its parts, and the wait between frames |
| Draw | One call to `GScreenClass::Render` | `draw.*`: terrain, objects, effects, interface |
| Present | One `Present` call that reaches the presenter | `present.*`: texture upload and the bgfx frame |

A phase nested in another phase also adds to the outer one. `frame.objects` contains
`frame.pathfind` and `frame.threat`, and `draw.objects` contains `draw.voxels` and `draw.particles`.
The phase table in `code/perfstat.cpp` names each phase's parent; the overlay builds its breakdown
from it. `frame.objects` covers the object AI loop alone, not `map`, `tactical`, `factories` or `houses`.
`frame.threat` contains `frame.ring` (the cell ring walk of an area or range scan) and `frame.eval`
(the `Evaluate_Object` calls that the ring walk makes for the occupant of a cell). Those calls are the only
ones in `frame.eval`; the full-map scan's calls are in `frame.threat` alone. The ring walk's own cost,
without its occupant evaluations, is `frame.ring` minus `frame.eval`. That remainder holds the per-cell tests
and `Evaluate_Just_Cell`, which are not timed separately, because a clock read per cell would cost more than
the cell.
`draw.total` includes the present that a draw starts, so draw and present time overlap.

## Perf lines

Each second the log gets a window line, the frame, draw, present and gap lines, and the count line:

```text
Perf: window 1000 ms, 60 game frames, 233 draws, 184 presents
Perf frame ms avg/p95/max: logic 1.36/2.06/2.61, ...
Perf draw ms avg/p95/max: total 4.74/7.34/38.89, ...
Perf present ms avg/p95/max: total 2.34/3.23/17.14, ...
Perf gap ms avg/p95/max: present 16.68/17.05/31.20
Perf count: objects 32925, voxels 4120, ..., draws skipped 3
Pacing: 60 ticks in 1000.0 ms, interval ms min/mean/max/sd 16.640/16.667/16.702/0.012, cpu 85.2 ms
```

Each phase reads `average/p95/worst` in milliseconds over the samples taken in that second. The p95
is the nearest-rank 95th percentile. Counts are totals for the second.

The `Pacing` line times the game frames themselves. `interval` is the time between the ends of two
consecutive frame waits: its minimum, mean, maximum and standard deviation over the second, which show
how evenly the game is paced. A campaign or skirmish at game speed 1 should read a mean of 22.222 ms (45 frames a second) and at game speed 2 a mean of 33.333 ms (30 frames a second); with `ClassicGameSpeeds=yes` they read 16.000 ms and 32.000 ms, and 32.000 ms in any campaign. A slow frame is not made up by shorter ones, so a mean above the target is expected after a spike and a mean below it never is. `cpu` is the
processor time (kernel and user, all threads) that the process used in the window, so the waits are
idle when it stays well below the window length.

`present.gputime` is the GPU time of the newest frame the GPU finished, from `bgfx::getStats`. bgfx
measures it a frame or more behind the present that records it, so read it as the GPU cost per present,
not as part of `present.total`. A present whose renderer gives no GPU timer adds zero.

`present.gpumapshadow`, `present.gpumapdraw` and `present.gpumapmask` are the parts of that time the views of the
GPU map pass took: the shadow mask, the scene with its sonic wave views, and the emissive plane and mask. bgfx times
a view between two GPU timestamps, so while the GPU waits for work a view's time is mostly the time the renderer took
to hand over its draw calls, and it falls with the number of draw calls and state changes rather than with the
pixels drawn. The game turns bgfx's view timers on only while the Perf lines or the overlay record.

The gap line has one sample per present that reaches the presenter: the time from that present's start
to the start of the next one. Its worst value is the longest interval between two presents in the second.

## Performance overlay

The performance overlay shows the frame rates, two frame-time graphs and the time of each phase over
the top left of the map view. It is for testers: turn it on where the game runs badly and take a
screenshot for the report. The code is in `code/ui/dev/uiperfoverlay.cpp`.

- The [`PerfOverlay` command](../manual/content/commands/perfoverlay.md) cycles it through Basic, Detailed and off.
- The [`PerfOverlay` key](../manual/content/keys/perfoverlay--client-settings.md) sets the level at start.

It is drawn with Dear ImGui at the window's own resolution, after the frame, so it shows with
`GpuRender` on and off, in both interfaces and with the render thread. Its text is about 13 pixels high
when the frame is shown at its own size and is enlarged with the frame, to twice that at 3840x2160
with the automatic interface scale. It shows only while a game runs,
not over the menu battle or an open menu. It stays inside the map view, left of the modern build panel
and above the command bar; where the Detailed level is taller than that space, its last lines are cut.

| Level | Shows |
|---|---|
| Basic | The game and drawn frame rates with their frame times, the two graphs, the build and the overlay's own cost |
| Detailed | Also the time of each phase, the counts, and the window, zoom, renderer, `GpuRender`, interface and render thread |

### What the numbers are

Every number covers the samples of the last 5 seconds, at most 2,048 of each kind.

| Number | How it is computed |
|---|---|
| Game fps | 1000 divided by the average time from the end of one game frame to the end of the next, the interval the `Pacing` line measures |
| Game now, avg, worst | The newest, average and largest of those intervals |
| 1% low | 1000 divided by the nearest-rank 99th percentile of the intervals: the rate the slowest 1% of frames ran at |
| logic avg, max | `frame.logic` per game frame |
| Drawn fps, now, avg, worst, 1% low | The same, from the time between the starts of two presents, as on the `Perf gap` line |
| draw avg, max | `draw.total` per draw; it includes the present the draw starts |

The graphs show the last 300 frames, the newest at the right, one column each, on a fixed scale of 0
to 50 ms with dashed lines labelled 16.7 ms (60 frames a second) and 33.3 ms (30 a second). A column
over 50 ms is cut at the top and marked with a triangle above it. In the game graph the grey column is
the interval and the white part of it is the logic. The drawn graph shows the time between presents.

The breakdown has one row per phase of the phase table, the game frame on the left and the draw and
present on the right. A row shows the average and worst time per sample of its kind and a bar of the
average, full width at 16.7 ms. An indented row is part of the row above it, so a row and its indented
rows do not add up. Rows marked `~` (`pathfind`, `threat`, `detach`) run inside several rows: the path
search mostly in `objects`, the target scans in `objects`, `teams` and `houses`, and `detach` in whatever
removed the object. `gputime` is not part of the present's `total`. A row whose average is under
0.005 ms and whose worst is under 0.05 ms is left out.

The counts are the totals of the last whole second, as on the `Perf count` line, and the number of
objects and of units and structures in the game.

A game frame interval includes any time no game frame ran, such as a held window capture or a
paused game, so the frame after it shows as one long interval.

### Cost

While the overlay is off, it costs the flag test of each timed scope and one test of the level each
interface pass. While it is on, recording is on, so the timed scopes read the clock as they do with
`PerfLog=yes`. Building the overlay took 0.07 to 0.19 ms at Basic and 0.17 to 0.37 ms at Detailed per
game frame, and drawing it 0.004 to 0.023 ms per present, at 3840x2160 and 800x600, with other work
on the machine. The drawing is part
of `present.total`. The overlay's last line shows both times. In two alternating pairs of the first
1,600 frames of the large battle at 3840x2160 with `GpuRender` and `RenderFrameRate=240`, Detailed
against off with the Perf lines on in both, the process used 582 and 629 ms of processor time a second
against 565 and 589, and the phase averages differed by less than the noise between the pairs.

The overlay reads the timings and counts and changes nothing the simulation reads.

The `perfoverlay <0|1|2|report>` autotest step sets the level or logs the overlay's numbers
([AUTOTEST.md](AUTOTEST.md)).

## Skipped draws

With `RenderFrameRate` above zero, the wait between two game frames redraws the view each
`1000 / RenderFrameRate` ms, timed on the nanosecond clock. A due redraw is skipped when less time is left in the wait than the last
redraw took (`mainloop.cpp`, `Sync_Delay`). `draws skipped` counts a skip at most once for each interval
between two redraws that happen, so a due redraw that is skipped again and again adds one. The counter stays at zero with `RenderFrameRate=0`, which has no such loop.

| Count | Meaning |
|---|---|
| `objects` | Objects that `Tactical::Draw_Objects` visits, not counting terrain objects |
| `voxels` | Voxel draws of a body or turret, not counting shadows |
| `voxel hit`, `voxel miss` | Cache-eligible voxel draws found in or missing from the cache, when the draw is not between game frames. A draw that uses a [kept picture of a body without a key](#kept-pictures-of-uncached-voxel-types) counts as a hit |
| `voxel smooth hit`, `voxel smooth miss` | The same, for draws between game frames, where the facing is blended toward the previous frame's |
| `voxel uncached` | Voxel draws that do not use the cache: aircraft bodies, a body with no cacheable pose (for example tilting), a turret part while its recoil is under way, and a body of a type with `DisableVoxelCache=yes`, each when no picture is kept for its inputs |
| `particles` | Particle draws |
| `paths` | Path searches (`AStarClass::Find_Path`) |
| `threats` | Target scans (`TechnoClass::Greatest_Threat`), counted at the base class |
| `object ai` | Object AI calls |
| `upload bytes`, `uploads` | Bytes sent to textures, and the texture updates that sent them. A texture update sends only the tiles that changed since the last one, so a still picture adds nothing |
| `scans ring`, `scans air`, `scans full` | Target scans by path: area and range scans that walk the cell ring, scans that walk the aircraft and air-layer lists, and full-map scans. One scan can count in both `scans ring` and `scans air` |
| `scan targeting`, `scan mission`, `scan team`, `scan house` | `Greatest_Threat` calls from `Target_Something_Nearby`, from foot area scans (attack move, patrol, guard area), from team AI, and from house AI (quarry). The remaining scans are in `threats` but in none of these four |
| `ring cells` | Ring cells on the radar map that the cell walk visits, counted per area or range scan before any evaluation |
| `cell candidates` | `Evaluate_Cell` calls that found an occupant and passed it to `Evaluate_Object` |
| `object evals` | `Evaluate_Object` calls, from the ring walk and from full-map scans |
| `area modify` | `Area_Modify` calls, including the calls that return 1 at once for a weapon that is not suppressive |
| `weapon selects` | `What_Weapon_Should_I_Use` calls |
| `draws skipped` | Redraws that were due in the wait between game frames but had too little time left. See [Skipped draws](#skipped-draws) |
| `presents busy` | Presents put off because the render thread had not finished the last frame. It stays at zero without `RenderThread`. See [RENDER_THREAD.md](RENDER_THREAD.md) |
| `gpu voxel parts`, `gpu voxel direct`, `gpu voxel faces` | With `GpuVoxels=yes`, the voxel parts of the passes the GPU drew, those of them a blit shows, and the cube faces their draws submitted, counted only at a voxel scale above 1 and `GpuVoxelLayerDepth=Shared`. See [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md) |
| `gpu voxel draws`, `gpu voxel layers`, `gpu voxel shadow layers`, `gpu voxel vertices` | With `GpuVoxels=yes`, the draw calls submitted for voxel layers, the layers those calls hold, the shadow layers among them, and the vertices of the calls. |
| `gpu voxel visible made` | The visible sets made for layers that kept their projection (`GpuVoxelVisibleSets`, [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md)). A second with many is one in which the view met many new objects or angles. |
| `logic over 20 ms`, `logic over 33 ms`, `logic over 50 ms` | Game frames whose `frame.logic` took longer than 20, 33 or 50 ms. A frame over 50 ms counts in all three |
| `presents held` | Presents whose hand-over to the renderer (`present.gpu`) took longer than a quarter of the present interval, so the display held them. See [Presents faster than the display](#presents-faster-than-the-display) |
| `path fail hits` | Path searches skipped because the same search failed and nothing it reads has changed. See [Failed path searches](#failed-path-searches) |
| `path fail records` | Failed searches recorded for that |
| `gpu frame compares` | Shape frames the recorder of the GPU map pass compared with their source: once a pass for each frame in view whose memory is not registered, and every frame under the upload check ([GPU_MAP.md](GPU_MAP.md#kept-copies)) |
| `gpu arena bytes`, `gpu quad draws` | Of the passes the GPU drew: the colour indices copied into the pass because their picture is not in the atlas, and the draw calls submitted for quads |
| `gpu kept draws` | Object draws a pass took from the pass before in place of drawing the object, which happens between game frames with `GpuKeptDraws=yes` ([GPU_MAP.md](GPU_MAP.md#draw-keys) has the timings) |
| `gpu moved draws`, `gpu kept orders` | With `GpuKeptDraws=yes`: object draws made again although the kept draw differed only in where it lies (a scroll, or an object between two positions); and passes that took the blit order of the pass before because their blits lay the same |

The `ring cells` counter is taken only when the cell walk runs. Each radar-map ring cell the walk visits adds one
counter increment while recording.

## Presents faster than the display

A present starts at most once per present interval, which is one display refresh (or one frame of `FrameRateLimit`), timed on the nanosecond clock (`VideoPresentPaceClass` in `videodirty.h`). Presents keep to that interval on the clock: one that comes late, because the frame that reached the deadline was still drawing, lets the next come up to half an interval early, so a draw loop paced at the display rate presents on every draw. Over any stretch longer than an interval, presents average at most one per interval.

When the hand-over of a frame to the renderer (`present.gpu`) takes longer than a quarter of the interval, the display held the present back, and the next present waits a whole interval from the end of that one. `presents held` counts these. Without this, presents at exactly the display's nominal rate can settle into a state where the display holds every present: one run in six did so at 3840x2160.

Before, the interval was whole milliseconds: 1000 / 240 gave 4 ms on a 240 Hz display, so uncapped frames could present up to 250 times a second. The presents then outran the display, `present.gputime` read the refresh period (4.13 ms), and every present waited in `present.gpu` (about 2 ms on average) for the display to free a buffer. Whether a run fell into that state depended on how short the frames were, so a cheaper frame could make the game slower; the classic command strip document did that. The game frame rate in that state swung between runs and between one-second windows.

The script `classic-sidebar-perf.txt`, which is no longer in the repository, at 3840x2160, uncapped, six alternating runs of each build, medians of the runs (game frames a second over the whole run, and the medians of the one-second windows):

| Build | Game frames/s, whole run | Game frames/s, windows | Presents/s | `present.gpu` ms | `present.gputime` ms |
|---|---|---|---|---|---|
| Before the strip document, whole-millisecond interval | 415 (285 to 543) | 281 | 239 | 1.99 | 4.13 |
| Strip document, whole-millisecond interval | 275 (256 to 388) | 247 | 239 | 2.45 | 4.14 |
| Strip document, paced presents | 785 (736 to 826) | 733 | 238 | 0.15 | 2.2 |

With paced presents `presents held` reads 0 to 2 a second in that script. With the game frame limit on, the presents a second and their gaps are the same as before (180 a second in the same script at 45 game frames a second).

## Benchmark

`tests/autotest/bench-large-battle.txt` runs a fixed battle for 7200 game frames on XMP08T2 and then
quits. It places 336 objects on frame 10: the player and three computer houses each get 40
vehicles, 40 infantry and two aircraft, and eight destroyers sit on the lake. The houses are named
with `houseunit` by their position in the house list (`#1` to `#3`). From frame 600 on, the computer
houses hunt, the player moves its forces across the map, and focus-fire orders go out.
`bench-large-battle-zoomed-out.txt` is the same battle with the view set to `zoom 0.5`; on XMP08T2 that is zoom 1.00 at 3840x2160, because the map is small.
`bench-large-battle-xmp04-zoomed-out.txt` is a battle of the same size on XMP04T8, the largest stock map, with the map revealed, for 3840x2160 at the furthest zoom (0.50, a 7546x4245 view); run it with `-Map XMP04T8.MAP -Width 3840 -Height 2160` and three computer players.
`bench-large-battle-revealed.txt` and `bench-large-battle-revealed-zoomed-out.txt` reveal the map first, and `bench-large-battle-scrolling.txt` moves the view around the middle of the map every four game frames; these three stop at frame 3600.

```text
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/perf_bench.ps1 -Build <build name> -Runs 3
```

The script runs `scripts/run_autotest.ps1` in the workspace that holds the worktree, at 1920x1080
with `RenderFrameRate=240` (`-Width`, `-Height` and `-RenderFrameRate` change them), three computer players and game speed 1. It copies each run's debug log
to `scratch-agent\perf` and prints a summary table of frames, draws and presents per second, and the
mean, p95 and worst time for each phase and the mean count per second. The first five seconds of
each run are left out. `-Logs <file>...` summarises logs that already exist.

The summary's p95 is the 95th percentile of the per-second p95 values, and its max is the largest
per-second worst. These are not percentiles of every sample in the run.

## Path search benchmarks

Two benchmarks load the path search, which the small-map large battle barely does (about 31 searches a second).

- `tests/autotest/bench-bigmap-crossing.txt` puts two armies of 90 vehicles and 90 infantry about 200 cells apart on XMP22S8 and sends them across the map for 7200 frames. Run it with `scripts/perf_bench.ps1 -Build <build name> -Script <worktree>/tests/autotest/bench-bigmap-crossing.txt -Map XMP22S8.MAP -AIPlayers 1`.
- `tests/autotest/bench-mission-all02.txt` plays Yuri's Revenge Allied 2 with a 240-unit army. Add `-Map ALL02UMD.MAP -Campaign`.

On the big-map crossing, `frame.pathfind` is 68% of `frame.logic` (about 2.3 of 3.5 ms). A search spends about 22% in the hierarchical zone search and 78% in the cell search; `Can_Enter_Cell` is about 35% of the whole search. Retries and searches without the zone corridor are under 0.2% of searches there; in ALL02 most cell searches fail and retry. The worst frames (about 110 to 140 ms in both benchmarks) are one frame with 255 to 270 searches, started when a group is ordered across the map. No single search takes more than 3.4 ms.

## Path search speed-ups

Two changes leave every path as it was.

- Corridor cache. A first-try zone search depends only on its start and goal zones on the three levels, its movement zone and the zone graph, and for a unit that avoids threats also on how much it avoids them and on its house's threat map (`HouseClass::ThreatMapID` names the state of that map). `AStarClass::Find_Path_Hierarchical` keeps the result of such a search in a 1,024-slot table and, on a repeat, writes the same path lists, counts and corridor stamps without searching. A failed search is kept too, and a repeat returns the failure. Retries (banned edges) are never cached. Every function that changes the zone graph calls `Search.Invalidate_Hierarchical_Cache`; so do `AStarClass::Reset` and `Update_Map_Dimensions`. On the big-map crossing 88% of lookups hit.
- Prefetch. When the cell search expands a node, it starts the cache misses for the eight neighbours' cells, zone entries and visit stamps together before it reads them.

Two environment variables are for debugging. `OPENYR_ASTAR_CACHE=0` turns the cache off. `OPENYR_ASTAR_CHECK=1` runs the real zone search beside every hit and logs `AStar cache check: ... differences` every 5,000 comparisons and a `DIFFERENCE` line for any mismatch. The big-map crossing compared 45,000 hits and ALL02 40,000 hits with no difference.

Means of three runs, with other load on the machine (ms):

| Benchmark | `frame.pathfind` before | after | `frame.logic` before | after | p95 logic after | worst logic after |
|---|---:|---:|---:|---:|---:|---:|
| Big-map crossing | 2.31 | 1.84 | 3.51 | 3.05 | 12.0 | 116 |
| ALL02 mission | 0.57 | 0.42 | 2.24 | 1.67 | 6.3 | 134 |
| Large battle | 0.008 | 0.006 | 0.99 | 0.97 | 1.9 | 13 |

The big-map "before" is the cache turned off, before the prefetch; the ALL02 "before" is a separate single run of the original code.

## Failed path searches

A unit that cannot reach its goal asks again at every Area Guard cycle and every time gets the same failure after the same long search: the Mental Omega missions AHYST (two Psi Corps Stingers, 4,500 cells a search), EGODSEND (one infantry, 11,900 failed requests in 6,000 frames) and FCAPSULE have such units. gamemd repeats these searches too, and we keep the repeat; `AStarClass::Find_Path` now answers it without searching while nothing the search reads has changed. The answer, and everything the game state sees of the search, is the same as the search's.

A request is the start cell, the goal cell, the mover's type, whether it is on a bridge, locked, allowed to leave the map or tethered, the scenario-init flag, and whether `PathUnrestrictedFallback` is on (a search with the fallback can succeed where one without it fails, so the two never share a record). Only requests that are certain to depend on nothing else are kept: units and infantry that are not trains, tunnellers or restricted to a land type, searched with `max_loops` -1, no zone override and `AVOIDANCE_NONE`, on the main pathfinder (the worker pathfinders of `ParallelPaths` keep nothing). A request that fails once is noted; when it fails a second time, that search runs with a recorder beside it, and the record is kept in a 256-slot table (`code/pathfail.h`, `PathFailCache`). Records are dropped when the zone graph changes (`Invalidate_Hierarchical_Cache`, which every zone rebuild already calls). The zone corridor of a unit that avoids threats follows the threat map, which the record does not hold, so its record keeps the closure proof alone and its key says that the unit avoids threats ([Missions beyond Epsilon 22](#game-logic-on-missions-beyond-epsilon-22-december-2026)).

A record holds up to two proofs that the search would fail again, and the request is skipped when either holds.

- Closure. After the failed search, `Compute_Fail_Closure` floods every cell and bridge level the cell search could ever reach from the start, taking every step the mover may take and ignoring the zone corridor, step costs and the search's limits. If the flood reaches the goal, or a cell beside it on nearly the same level, the request has no closure proof. The first flood goes through every occupied, reserved, walled or crate cell as if it were open. When that one stays away from the goal, the terrain alone shuts the goal off, and few steps need another look. Otherwise a second flood takes the verdicts as they are. The proof is the list of steps the flood was refused, without those the levels, the bridges or the edge of the map refuse and those that lead back into the flood. Only a listed step can open the way, so the proof holds while every one is still refused. A step into a cell that held nothing was refused by the ground; it is tested again only when something now stands in the cell, and otherwise holds while the terrain of the cells the flood read is unchanged. A step into an occupied, reserved, walled or crate cell is asked of the mover's cell entry test again each time. The proof is dropped when a flood exceeds 150,000 states or 60,000 refused steps.
- Exact replay. The recorder notes every cell the search read, as a signature of what the verdicts read of the terrain (heights, ramp, bridge flags, tunnel, passability, whether the ground is closed to the mover's speed type, a wall or crate overlay), whether it was occupied or reserved, and, for the cells the zone corridor skipped, whether objects stand beside it. It also notes the verdict and step cost of every occupied cell. The proof holds while every signature, occupancy flag and adjacency answer is the same and every noted verdict and cost comes out the same. It is dropped when more than 20,000 cells were read.

The terrain epoch of the closure proof is counted per block of 8 by 8 cells and per speed type. `CellClass::Recalc_Attributes` and `Set_Under_Bridge` add to it when a cell's height, ramp, tunnel or bridge flags change, or its land type changes whether the ground is closed to a speed type, in the blocks within two cells of it. A tiberium patch growing next to the cells a closure touched leaves it standing; a wall or a bridge changing inside it ends it.

What a skipped search leaves out has no effect on the game: it draws no random numbers (the check below compares the generator before and after), changes no object, and leaves the pathfinder's scratch tables, subzone lists and node pool as the previous search left them, which every search clears before use. The `Warning.  A* without HS` and `Regular findpath failure` lines of the log are written again from the record, with the mover's current mission. The closure proof can show a retry count that differs from the one a new search would make, since the retries follow the order of the cell search; the lines written are those of the search that was recorded. The `PERF_COUNT_PATHS` count and the `frame.pathfind` phase still cover the request, and `path fail hits` and `path fail records` count the skipped and recorded ones.

Two environment variables are for debugging. `OPENYR_PATHFAIL_CACHE=0` turns the table off. `OPENYR_PATHFAIL_CHECK=1` runs the real search beside every hit and logs `PATHFAIL CHECK DIFFERENCE` when the search finds a path, draws a random number or, for an exact replay, writes other log lines; it logs `PATHFAIL CHECK:` with the counts every 100 comparisons, and the reason each dropped record no longer held.

Each run plays the mission for 6,000 frames with no input at 1920x1080 and logs a `hash` line every 30 frames (200 lines); the `frame.pathfind` and `frame.logic` means skip the first five seconds.

| Mission | `frame.pathfind` off | on | `frame.logic` off | on | skipped requests in the check run |
|---|---:|---:|---:|---:|---:|
| AHYST | 0.543 ms | 0.092 ms | 3.21 ms | 2.60 ms | 300 or more, all by closure |
| EGODSEND | 0.087 ms | 0.085 ms | 2.98 ms | 3.12 ms | 11,800 or more, by exact replay (10 cells a search) |
| FCAPSULE | 0.060 ms | with the check on only | 3.22 ms | | 200 or more, by exact replay |
| ETOTAL | 0.125 ms | with the check on only | 2.97 ms | | 100 or more, by exact replay |

The 200 `hash` lines are the same with the table on and off on all four missions, and with the check on for AHYST, FCAPSULE and ETOTAL; the check logged no difference. The 11,936 `Regular findpath failure` lines of EGODSEND are written in both runs. `tests/pathfailcache` holds the rules of when a record stands: its generation, the signature, occupancy and adjacency of each cell, the verdicts, the closure's terrain blocks and refused steps, and the limits.

## Parallel path searches

`ParallelPaths=yes` searches the paths of walking and driving units in batches on several threads. It is off by default. With it on, paths and the order of some first steps differ from the original game's, so it is a rule of the match: every player plays the same value.

Where a game takes `ParallelPaths` from, and what `PathThreads` sets, are on the key pages: [`ParallelPaths`](../manual/content/keys/parallelpaths--client-settings.md) and [`PathThreads`](../manual/content/keys/paththreads--client-settings.md). A saved game keeps the value it was started with. The thread count does not change any path, so players in one match can use different counts.

A frame makes two batches:

- Before the units move. Each walking or driving unit that will ask for a path in its turn gets that path searched from the map as it stands at the start of the frame. The unit takes the path when it asks with the same start, goal and avoidance.
- After the units move. A unit that asks for a path with none made for it stops its movement step and goes on a list. The list is searched after the last unit's turn, and each listed unit then repeats its movement step in list order. It starts moving in the same frame; only its place in the frame's order changes.

A player's order reaches its units between frames, so its paths are in the first batch of the next frame, the frame in which the original game searches them. A path a unit asks for during the second batch's repeat steps, and any path of another locomotor, is searched at once on the game thread.

Late-game benchmark, 8 threads, one run each (ms; the two games play out differently, so the figures compare whole runs):

| | `frame.pathfind` mean | worst one-second mean | `frame.logic` mean |
|---|---:|---:|---:|
| Off | 3.00 | 88.7 | 6.81 |
| On | 1.30 | 26.3 | 4.14 |

With it on, 86% of the path requests took a path from a batch. The largest second batch held 370 searches and took 16 ms on 8 threads and 104 ms on 1.

Four environment variables are for development. `OPENYR_PATH_AHEAD=<threads>` overrides the rule and the thread count; 0 turns the batches off. `OPENYR_PATH_THREADS=<threads>` sets the thread count alone; `scripts/run_netsync.ps1 -ParallelPaths -PathThreadsA 1 -PathThreadsB 8` uses it to pair two counts in one match. `OPENYR_PATH_AHEAD_CHECK=1` repeats every batch on one thread with a separate pathfinder and logs `PATHAHEAD CHECK DIFFERENCE` for any path that differs. `OPENYR_PATH_AHEAD_STATS=1` logs a `PATHAHEAD frame` line of counts every 600 frames. On the late-game benchmark the check found no difference, and runs with 1 and 8 threads gave the same 182 game-state hashes.

## Limits

- Each timer reads a clock twice, so the timed phases run slower than they do with recording off.
  Compare runs with the same setting.
- The object kinds (`infantry`, `unit`, `building`, `aircraft`, `other`) share one clock read per object: an
  object's time runs from the end of the object before it.
- The timed phases and the object kinds read the processor's time stamp counter on x64 Windows when the processor
  reports an invariant one, and `std::chrono::steady_clock` (the performance counter on Windows) otherwise. The length
  of a tick is measured against the performance counter for 2 ms when recording first starts.
- Only the phases listed above are timed. Work outside them is not in any phase. To find it, subtract
  the child phases from their parent; `draw.total` also covers the screen copy before the present.

## Texture updates

The presenter keeps a copy of what each texture holds and compares the next picture with it in tiles of
32 by 16 pixels. It sends the tiles that differ, as rectangles, and sends nothing when no tile differs.
The frame, the map layer under it and the emissive masks all go this way. A texture that was just created
is sent whole, and so is a picture of which half or more has changed. The `uploadverify` autotest step checks every update against the picture ([AUTOTEST.md](AUTOTEST.md)).

## Scrolling a large map view

A scroll used to copy the whole tile layer and send most of the tile layer and the depth buffer to the
GPU again, because a strip one pixel wide touches every row. The tile layer now scrolls in place and a
pass sends only the rectangles the map drew ([GPU_MAP.md](GPU_MAP.md#uploads)).

Measured on a large Mental Omega mission map zoomed fully out at 3840x2160, a view of 7680x4320 map
pixels, with `GpuRender=yes` on a GeForce RTX 4090, scrolling 12 pixels sideways, 8 pixels down, or
both in every game frame:

| Scroll | Before | After |
|---|---|---|
| Sideways | 230 ms a frame | 12.7 ms |
| Down | 50 ms | 16.8 ms |
| Diagonal | 245 ms | 16.7 ms |

The same view standing still takes about 10 ms a frame. A full redraw of that view takes about 370 ms.

## Ambient light fades in a large map view

Each step of an ambient light change used to redraw the whole tile layer. The layer now keeps its picture
through the fade and the GPU scales it ([GPU_MAP.md](GPU_MAP.md#light-fades)), with one full redraw when the
light has settled and one whenever the picture would have to be brightened by more than half.

Measured on the same mission and view, with the light stepping one unit about every frame, as game time
per frame over the whole fade:

| Fade | Before | After |
|---|---|---|
| From 85 down to 55 | 103 ms a frame | 12 ms |
| From 55 up to 90 | 94 ms | 16 ms |
| The mission's opening fade from 0 to 85 | 200 ms | 45 ms |

The opening fade starts from black, where each step is a large change, so it still redraws the layer ten
times on the way up. A later fade to black and back keeps the bright picture and redraws nothing.

A light source that appears, moves, changes or goes, and radiation that lights the ground, used to redraw
the whole tile layer as well. They now redraw the part of the layer that shows the cells whose lighting
changed. An 800-frame stretch of the same mission with two fades to black and back and 137 light source
changes took 31 ms a game frame with the fades deferred alone and 14 ms with both, of which drawing the
tile layer takes 1 ms.

`FastestGpu` ([manual](../manual/content/keys/fastestgpu--client-settings.md)) matters for these numbers:
on a computer with two graphics cards the game could start on the slower one, where the GPU pass of this
view alone took about 31 ms.

## Zoom changes

A change of the zoom keeps the map's drawn picture and draws only the edges the old view did not show, as far
as the screen shows them: during a glide out, each draw adds the part of the new edges the glide has brought on
screen, with 64 map pixels around it for the GPU effects that read nearby pixels, and the rest is drawn when the
glide ends, at a scroll, while a light fade is deferred or at a full redraw ([Drawing the new edges](#drawing-the-new-edges)). A
step inward draws nothing new unless the map's edge moves the view. While a zoom glides, the map is drawn
every frame at the zoom the glide drew last, so objects keep moving, and the presenter scales the part of
that picture the glide shows. The GPU pass's scene target and the presenter's map texture keep the size of the whole drawn
view through a glide.

The map's two surfaces and its depth and alpha buffers are made once, at load, for the largest map view the player's zoom allows on that screen. By default that view is 2560x1440 map pixels, since `ZoomOutView` ([manual](../manual/content/keys/zoomoutview--client-settings.md)) limits the zoom out to what the original game shows at 2560x1440; `ZoomOutView=4K` makes it 3840x2160, and with `DebugMode=yes` in a single-player game the limit does not apply. A scripted scene that zooms past the limit makes the surfaces again at its size. Each later change of the zoom uses part of
them: the tile layer, the depth buffer and the alpha buffer keep their contents where they are in memory,
and only the place where the view starts moves, as a scroll moves it. The part of the picture both views
show, with its emissive and shadow planes, is therefore neither copied nor sent to the GPU again; while the
GPU reads the tile layer in place, only the new edges of the three go up. The surfaces and buffers are made
again when the screen's map area changes size or place, and when the largest view grows past them, since
the zoom range follows the map's visible area. When the zoom returns to 1, the map surfaces are kept unused for the next zoom out, and
the depth and alpha buffers keep their size, until the screen's map area changes. The picture is drawn whole,
in the same buffers, while a light fade is deferred and with `OPENYR_NO_ZOOM_KEEP=1` in the environment.

The map surfaces and the depth and alpha buffers take the memory below once the zoom has changed, as the `Map view` and `Map surfaces` lines of the log give it (measured 2026-11-18). Each emissive plane, kept while Enhanced HDR highlights need it, adds one byte for each pixel of its surface's size. The last column gives the figure without the limit, which `DebugMode=yes` still allows.

| Screen | Furthest zoom | Largest view | Buffers made | Before the limit |
|---|---|---|---|---|
| 1920x1080 | 0.75 | 2560x1440 | 37 MB | 83 MB |
| 2560x1440 | 1.0 | 2560x1440 | none | 147 MB |
| 3840x2160, scale 1 | none | 3840x2160 | none | 320 MB |
| 3840x2160, scale 2 (automatic) | 0.75 | 2560x1440 | 37 MB | 320 MB |

The tile layer takes two thirds of the map surfaces' share, because its memory holds twice its largest picture for scrolling ([GPU_MAP.md](GPU_MAP.md#uploads)).

The settled picture is the one a full redraw gives. `tests/autotest/zoom-glide.txt` glides ten mouse-wheel steps out and ten back in on XMP22S8. Its `mapbuffers` lines show that the glide out changed the drawn zoom five times and that only the first change made buffers. It logs the map digest of the settled view as left and after a full redraw with `drawdigest 2`, which leaves out draws that repeat a frame's picture. Window shots taken during and after both glides matched pixel for pixel the shots of a run with `OPENYR_NO_ZOOM_KEEP=1`, in software and GPU drawing, at 1920x1080 on XMP22S8.

After a step the GPU receives only the edges of the tile layer and of the depth and alpha buffers; a rectangle named by both the buffers and the background pass goes up once. The first step sends the whole of the new tile layer and buffers. Measured 2026-11-17, every step after the first of a glide out took 0.3 to 3 ms in the zoom change itself and sent 5 to 55 MB (XMP22S8 and XMP04T8 at their own screen sizes); when each step made new surfaces and buffers it took 6 to 86 ms and sent 27 to 321 MB.

Two costs remain, measured 2026-11-17. In software drawing the presenter sends the whole map picture with every present, zoomed or not. At 3840x2160 on XMP04T8 the view shot as the glide out left it differs from a run with `OPENYR_NO_ZOOM_KEEP=1` in 57 pixels, and the settled view after the glide in differs in 66 pixels even when it is redrawn whole; the build before the picture was kept shows the same pictures, and the cause is not known.

### GPU textures at a zoom step

A texture is made when a pass first uses it. A ten-notch glide out at 3840x2160 on ETOTAL (`ZoomOutView=4K`, `InterfaceScale=2`) makes 10 textures (150 MB), one scene target for each size the view takes; it made 90 textures (830 MB) when every step made the scene target, its depth attachment, the post target and the other full-view textures again. The shadow mask of `ShadowStacking=no` is made for the largest view the zoom allows and used from its corner, so a step makes none. The scene target, the emissive mask target and the depth attachments keep the exact size of the pass, because the presenter finds a map pixel by texture coordinate, and a larger texture moves some pixels (a magnification of 1.5 puts a texel boundary on every third column). The first step presents in about 16 ms and draws in about 25 ms, since the map surfaces are made at load and kept as spares while the zoom is 1 (the depth and alpha buffers are made at load for the largest view the limit allows), so the first wheel notch makes no buffer.

The remaining cost of a step is the software drawing of the edges the new view adds, which grew with each step from 4 to 29 ms of `draw.terrain` at the 3840x2160 view. [Drawing the new edges](#drawing-the-new-edges) spreads it over the glide.

Measured 2026-11-18 in ten-notch glides out on ETOTAL after its opening scene (two runs of each build, the machine busy with three to five other games and compilers): with GPU drawing the worst frame and the stall fell by about a fifth at 3840x2160 with the 4K limit and by more at 1920x1080, and stayed within the spread of the runs elsewhere. A step costs about what it did, because the new edges take most of it. The default view (the 2560x1440 limit) holds about 60 MB less video memory with GPU drawing than before, and about 140 MB less with `GpuVoxels`. The render thread was off.

### Drawing the new edges

Measured on ETOTAL at 3840x2160 with `InterfaceScale=2` and `ZoomOutView=4K`, where a ten-notch glide out takes the view from
1920x1080 to 3840x2160 map pixels. Each step used to register the whole ring of new edges, four or five rectangles, as dirty
areas, and the next draw drew all of it through the same per-cell path a scroll strip takes. Cells that reach into the kept
picture are clipped to the ring, nothing is drawn twice, and the shroud and the depth and alpha buffers are reset only over the
ring. The cost was simply the size of the ring:

| Step view | New pixels | Cells drawn | Edge drawing, software | GPU drawing |
|---|---|---|---|---|
| 2021x1136 | 0.22 million | 412 | 3.4 ms | 3.2 ms |
| 2560x1440 | 0.45 million | 885 | 6.5 ms | 7.1 ms |
| 3200x1800 | 0.86 million | 1,397 | 8.9 ms | 10.9 ms |
| 3840x2160 | 1.44 million | 1,982 | 14.3 ms | 15.5 ms |

That is 5 to 8 microseconds a cell, about what a scroll strip costs (4.7 microseconds a cell for 12-pixel strips on a 1600x900 view). With GPU drawing about 40% of it is the first write to each memory page of the tile layer and the depth and alpha buffers after the GPU pass took their written pages. A step leaves the ring in the depth and alpha buffers as it was (`RingBuffer16::Move_Area` with `clear_edges` false, the base of `ZBuffer` and `ABuffer`), since the edges are registered as dirty areas and drawing them resets those entries first; that took a step's buffer fitting from about 2.3 ms to under 0.1 ms at the 3840x2160 view.

A glide shows the new edges only gradually, so a draw now adds only the part of them on screen (`Tactical::Register_Undrawn_Edges`).
The largest edge drawing in one draw at the 3840x2160 view fell from 15.5 ms to about 7 ms; the total is the same, spread over
the frames the glide takes. Drawing more than is shown in each frame, up to 150,000 or 300,000 pixels, did not lower the worst
frames, because most of a step's edges come on screen in the two or three frames after its notch; it is not in the build.

The GPU keeps the textures of both tile layers, makes the map's when the map surfaces are made at load, and sends only what was written to a layer since it was last read ([GPU_MAP.md](GPU_MAP.md#uploads)); the first step out from zoom 1 presents in 3.7 ms where it took 10.6 ms. The spare map surface is cleared when it is put aside at the end of a glide back to 1. The first step still copies the kept picture into the map's tile layer, which takes about 0.5 ms because the masks of the spare surfaces stay bound and are cleared with the spare; with the emissive masks on, the spare masks hold about 7 MB at the default view (2560x1440) and 17 MB at the 4K view while the zoom is 1. `tests/autotest/zoom-spare-masks.txt` checks that they are bound and zero ([AUTOTEST.md](AUTOTEST.md)).

Measured 2026-11-18 on ETOTAL at 3840x2160 (`InterfaceScale=Auto`, `GpuRender=yes`, no frame limit, no dev mode, two alternating runs of each build, one other game running): the `Map view` log lines of a glide out added up to 21.8 to 22.2 ms with `ZoomOutView=4K` (10 steps) and 12.0 to 12.1 ms with the default (5 steps) before, and 1.5 to 2.0 ms after. The worst frame and the stall stayed within the spread of the runs, because the worst frame of a glide is a draw, not a step; a frame of this scene takes 30 to 37 ms at this view on this machine.

With the edges drawn gradually, the longest frame of a ten-notch glide out on ETOTAL (`InterfaceScale=Auto`, which is 2 here; two runs of each build, one other game running) fell by a quarter to a third at the 4K view (GPU drawing 30.3 to 31.3 ms to 19.6 to 24.5 ms; software 45.6 to 52.6 ms to 38.6 to 40.9 ms) and stayed within the spread at the default view. The total stall does not fall, since the same edges are drawn and the frames that draw them now lie above the median. The glide back in is unchanged. A settled frame at the 3840x2160 view takes about 8 ms with GPU drawing, so the frames of a glide out, about 20 ms at its end, are still twice that; what remains is the drawing of the edges the glide shows and the clearing of the depth and alpha buffers at each step.

Window shots of ten-notch glides out and in at 21 frames matched the build before pixel for pixel in software drawing on XMP22S8, and differed in at most a few dozen pixels in one to five blocks of 16 by 16 pixels elsewhere, as two runs of one build do. `tests/autotest/zoom-glide-steps.txt` shoots the view after every step for this comparison against a run with `OPENYR_NO_ZOOM_KEEP=1`.

We did not try showing the kept picture stretched while the edges are drawn later: such a frame would differ from a full redraw at that frame's zoom.

### History of the zoom change

Before the picture was kept across zoom changes, each step at 3840x2160 made the map surfaces and the buffers again and redrew the tile layer. Keeping the picture, still with new buffers at each step, cut the glide out on XMP04T8 at 3840x2160 from about 2,200 ms to about 1,100 ms in software drawing and from about 1,400 ms to about 925 ms with GPU drawing (two runs each, `zoom-glide.txt` without the frame limit). Window shots of the settled view, mid-glide and after a full redraw, in both drawing modes, with the render thread on and off, matched the build before the change except in the few blocks where two runs of that build differ. The git history of this file holds the per-step tables.

## Start-up with a large mod

A start with Mental Omega (790 loose maps, rules of about 2 MB) to the title menu with the menu battle on took 6.2 s, and about 20 s on a first start after the computer was switched on, most of it reading the head of every loose map from the disk. [Start-up time and file reads](#start-up-time-and-file-reads) has the later figures. These four changes removed most of the difference:

- With a mod active, the only time loose `.MAP` files are listed, the name and flags of each are kept in `mapinfo.cache` in the player's folder, with the
  file's size and time of last change. A file that changed, or a new one, is read as before.
- The outcome of each INI check is kept in `inicheck.cache` there, with a signature of the catalog and of every
  text the check read. An unchanged file gets one line in the log with its counts and its findings are not
  listed again; delete the file to have them listed. A test run always lists them, unless `[IniCheck]
  KeepInTests=yes` is set.
- The menu battle picks its map by trying maps in a shuffled order and reading each as it is tried, where it
  used to read the start positions of every listed map first; the count of each map is kept for the session.
- The loading notice names the part of the start-up in progress and shows a bar.

## Start-up time and file reads

From `WinMain` until the title menu stands or a game starts, the debug log gets `STARTUP` lines (`code/startuptrace.h`):
one per start-up step with the time since the process started, the megabytes read so far and the files opened so far,
one per archive mounted or cached and per INI file read, with its time and size, and a summary when the title menu
stands. The summary gives the opens, probes, reads and bytes of the file layer, the distinct bytes, the process's own
read counters, the fifteen files read most, the counts by file type and by archive member type, and a `STARTUP order:`
line listing the steps in order. After the summary the trace costs one flag test per file operation.

The "cold disk" line of the summary estimates what a first start after switching the computer on has to read: the
distinct bytes read through file handles, the pages of mapped archive members that were read, and one seek per file
opened, per seek that moves and per view. We measure this way because emptying the system file cache needs
administrator rights.

Measured to the title menu in test runs at 800x600 with two other test games running, with the INI check outcome kept
as in a normal start. "Battle" is the menu battle on a fixed map; the plain game's battle map is `XMP29U2.MAP`.

| Start | First frame | Loading notice | Title menu | MB read | Files opened | Cold disk |
|---|---|---|---|---|---|---|
| Mental Omega, battle, before | 1.02 s | 1.52 s | 5.97 s | 449 | 5,519 | 432 MB, 10,695 seeks |
| Mental Omega, battle, after | 0.44 s | 0.74 s | 2.47 s | 103 | 229 | 165 MB, 2,415 seeks |
| Mental Omega, before | 1.03 s | 1.52 s | 2.30 s | 73 | 189 | 64 MB, 246 seeks |
| Mental Omega, after | 0.38 s | 0.64 s | 1.01 s | 66 | 122 | 63 MB, 153 seeks |
| Plain game, battle, before | 1.06 s | 1.39 s | 2.77 s | 107 | 1,308 | 98 MB, 2,464 seeks |
| Plain game, battle, after | 0.37 s | 0.60 s | 1.07 s | 64 | 217 | 76 MB, 941 seeks |
| Plain game, before | 1.05 s | 1.37 s | 1.68 s | 63 | 313 | 57 MB, 525 seeks |
| Plain game, after | 0.37 s | 0.61 s | 0.81 s | 59 | 120 | 58 MB, 348 seeks |

- A member of an archive that keeps its members in memory, such as a mod's archives, was read whole on its first
  `Retrieve`. A member of 256 KB or more is now a copy-on-write view of the archive file, so only the pages that are
  read come from the disk, and a smaller one is copied out of a view without a file handle of its own. With Mental
  Omega the menu battle retrieved about 3,000 shapes, 280 MB, and read little more than their headers.
- A member of 1 MB or less of an archive on disk, other than a nested archive, is opened as a view of the archive file
  instead of opening the archive file again. With Mental Omega this took the voxel loads of the menu battle from about
  2,000 opens of the archive to none.
- The crash reporter loads the symbol file, about 120 MB for a release build with its symbols, on a thread of its own. It took half a
  second before the window opened. A crash report waits up to five seconds for it.
- File probes are answered from folder listings (`FileProbeScope`) while a map is read as well as while its rules are,
  while the scores are looked for and while the scenario list is built. With Mental Omega, 134 scores were each looked
  for under every sound file extension in every search folder.
- A loose map file is no longer looked for again when the scenario list is built, and the string tables are read whole
  before they are parsed instead of a few bytes at a time.

The `typesread` checksums of the menu battle's rules, the multiplayer `Sync` checksum among them, are the same before and after for the plain game and for Mental Omega; the string table counts, the scores found and the scenario list did not change. `tests/autotest/startup-marks.txt` and `tests/autotest/mo-startup-marks.txt` check the step order and these checksums, and the `mixmembers` unit test checks that a member reads the same through a view as through a file handle.

What is left: the renderer's start, about 0.3 s before the first frame; the four main archives and the theater
archives, about 80 MB, which are read whole because their digest is checked; and with Mental Omega, the menu battle's
"Reading the rules" step, about 1 s of processor time, mostly reading the types and their voxel models.

## Reading the rules

The "Reading the rules..." step of a scenario load builds every type again from the rules, the art and the
map. Measured on the step alone in test runs, while other test games ran on the same computer:

| Load | Before | After |
|---|---|---|
| Mental Omega, FCAPSULE, first load of the run | 2.91 s | 1.42 s |
| Mental Omega, FCAPSULE, restarted | 1.63 s | 0.99 s |
| Stock campaign ALL01UMD, first load | 0.60 s | 0.26 s |
| Stock campaign ALL01UMD, restarted | 0.27 s | 0.19 s |
| Stock skirmish | 0.50 s | 0.22 s |

- Most of the art names the types ask for (voxel turrets and barrels, cameos) are in no folder, and each probe
  of a folder used to try to open the file. While the step runs, a probe for a name a folder does not hold is
  answered from one listing of that folder (`FileProbeScope`). The saved-game load does the same in its rules
  step. With Mental Omega this took the probes of a restarted mission (about 24,000) from 0.36 s to 0.08 s, and
  those of a first load (about 70,000) from 1.17 s to 0.23 s.
- A warhead used to look up four `Versus.` keys for every armor type, which with Mental Omega's armor types is
  most of the time spent on warheads, and the warheads are read twice. A warhead now looks up only the armor
  types its own `Versus.` keys name: 0.20 s and 0.19 s became 0.03 s each.

Every type comes out the same: for each load above the multiplayer checksum (`typesread` test command) was the same before and after, and the saved form of every type was the same byte for byte except for members no code sets (the wave colour of a weapon without one, now zero) and a few bytes of the projectile types and the rules, which also differ between two runs of one build. In the test runs the INI check of the map lists its findings on every load, about 0.2 s of the Mental Omega step that a normal game skips for a map it checked before. Building the voxel models of the vehicle types (0.2 s with Mental Omega) is now the largest part left.

## First frame after a load

The first frame draws the visible part of the map once, at the zoom the load leaves, and then once more when a mission's opening
sets the camera zoom. The Mental Omega mission SHAND once showed a 6 s main-thread stall that the hang watchdog pinned on the
first tile draw. The draw took about 14 ms. The 6 s was the load, which pumps no messages between its steps: the watchdog
allows a load 60 s, but the allowance ended with the load and the 6 s since the last pump was held against the first frame. The
watchdog now counts the end of a load as a pump, so the wait starts again there (`tests/autotest/hang-watchdog-load-end.txt`).

The tile layer of the first full draw, measured with counters in `Tactical::Draw_Tiles` and the `Render_Tiles` call, on a computer
running other test games, `InterfaceScale=Auto`, `GpuRender=yes`, `ZoomOutView=Original`:

| Mission | 640x480 | 1920x1080 | 3840x2160 |
|---|---|---|---|
| ALL01UMD (stock) | 379 cells, 3.0 ms | 2,521 cells, 11.7 ms | 9,420 cells, 51.4 ms |
| SHAND | 380 cells, 3.9 ms | 2,373 cells, 14.2 ms | 9,353 cells, 53.2 ms |
| ETOTAL | 359 cells, 1.6 ms | 2,330 cells, 11.9 ms | 9,202 cells, 48.9 ms |
| EMIGDAL | 425 cells, 4.8 ms | 2,387 cells, 13.4 ms | 9,420 cells, 69.8 ms |
| EGODSEND | 380 cells, 1.8 ms | 2,372 cells, 9.1 ms | 9,385 cells, 50.9 ms |

- The first draw covers the view only, and every tile it draws is read already: no tile art is loaded during it. The scenario
  load reads the tile art (529 tile types on SHAND, in the load's own step).
- The Mental Omega missions then draw a second time, 1,620 to 1,700 cells in 6 to 10 ms (1,230 to 1,250 cells at 640x480), after
  the opening's camera zoom changes the view. In the stock mission the next two draws were partial, 193 and 205 cells. The first draw cannot be skipped, since the zoom comes from a trigger that runs in the first game frame, after it.
- `GpuRender` and the two `ZoomOutView` values change the cell counts by none and the tile time by less than 2 ms. The zoom
  work (the fixed buffers, the zoom-out limit, the scaled selection list) did not touch `Draw_Tiles` or `Render_Tiles`, so the
  first frame draws what it drew before.
- From "game starts" to the first game frame SHAND takes 0.5 to 0.8 s at every window size and the stock mission 0.03 to 0.2 s.
  The window size does not change it, so it is the work of the first game frame, mostly its triggers, and not drawing.

The `tilecells` autotest step logs the cells the tile layer has drawn so far, and `tests/autotest/first-frame-cells.txt` logs
the count after the first draw of ALL01UMD at 1920x1080 (2,521) and 30 frames on, so a second or a larger first draw shows in a log.

## Voxel images

A voxel image is rendered once, kept run-length encoded in `VoxelStaticBuffer` (32,000,000 bytes) and
blitted from there on every later draw. A vehicle's hull is keyed by its facing, ramp and frame. In gamemd
its turret and barrel use the same kind of cache (`UnitClass::DrawAsVXL`, 0x73B470, through
`TechnoClass::Draw_Voxel`, 0x706640, with `VoxelTurretWeaponCache` and `VoxelTurretBarrelCache`).

Our turret and barrel keys are stricter than gamemd's, so a cached image is the one the draw matrix would
render: the hull's pose key, the hull facing, the turret facing, the turret frame or barrel pitch, and the
weapon slot of a multi-turret vehicle. A turret and a barrel each have a cache of their own
(`AuxVoxelIndex` and `AuxVoxel2Index`), so a barrel key never meets a hull key. A building's turret and
barrel are keyed by facing, frame and pitch, and only while both recoil offsets are zero. When the buffer
is full every cache is cleared, as before.

A turreted vehicle is assembled from its hull, turret and barrel on a 256 by 256 scratch surface and then
drawn to the map in one piece. The finished picture is cached too, keyed by the hull, turret and barrel
keys, and copied onto the scratch surface in place of the three part draws. A picture is kept only when it
lies wholly on the scratch surface and the buffer is less than half full, and these pictures are dropped
whenever any type's voxel images are cleared. The APC's water image, a `NoSpawnAlt` hull and types with
`DisableVoxelCache=yes` are not cached this way. In the first 1,500 frames of the large battle the map
draws matched hash for hash with and without this cache. At 3840x2160 with `GpuRender` and the frame rate
uncapped, the short benchmark rose from about 400 to about 530 pictures per second.

A cached picture of a vehicle in the normal visual state, not sinking, not warping and not split across a bridge is blitted straight to the map without the scratch surface, with the same pixels, depth and emissive values. A picture wholly outside the clip, like a voxel image or shadow there, is not drawn at all. In the short benchmark at 3840x2160 the time per voxel unit fell by about a third. Rows of a blit that the GPU recorder holds are walked only when they have emissive values to clear.

A vehicle whose shadow and turret picture are both cached no longer builds its draw and shadow matrices: the locomotor reports the cache keys without them, and the matrices are built only for a missing image. The time per voxel unit fell by about 1,000 of about 5,500 processor cycles.

A turretless vehicle whose hull image is cached no longer builds its draw matrix either, and passes the draw an identity matrix that a cached image never reads. Per `Unit_Draw_Voxel` call the median fell from about 5,900 to about 5,100 processor cycles in three alternating pairs of a benchmark with 10 armoured personnel carriers and 10 harvesters.

An aircraft body is cached as a vehicle hull is, keyed by the locomotor's key, the body frame and whether the aircraft is airborne (the locomotor's key does not carry that). A rocking aircraft, a dropship, a sinking one, a missile and a body frame of 32 or more still draw uncached. With 20 Orcas flying over the 4K view the `objects` phase fell from about 0.21 to about 0.07-0.12 ms and the `voxels` phase from about 0.06 to 0.00-0.01 ms in three alternating pairs. The draw digests of the run match with the cache on and off, in software and with `GpuRender`.

The presenter compares the frame's emissive mask with its copy only in rows that the mask's `Lit` flags say may hold a value, now or at the previous compare. Every other row is zero in both, so the copy already holds it. Where no row is lit, which is the usual case with `GpuRender`, the compare reads nothing. In three clean alternating pairs of the 4K benchmark `present.upload` fell from about 0.29 to about 0.21 ms and `present.total` from about 0.63 to about 0.50 ms.

The modern build panel is drawn eight pixels at a time. At 3840x2160 the `ui` phase of a picture fell from about 0.45 ms to about 0.09 ms with this change and the write watch change below.

The frame surface's write watch (`WriteWatch_Take` with `steady`) stops resetting a page that two takes in a row found written, because the next write to a reset page is a page fault of about 1,700 cycles. Such a page is reported as written in every take until a full reset, every 32 takes, so the areas redrawn every frame, such as the build panel, cost no faults, and a page that stops being written is still refilled and copied for up to 32 pictures. Only the frame surface uses it. In four alternating pairs of the 4K benchmark the draw phase fell from about 1.45 ms to about 1.1 ms per picture in quiet pairs.

Type tests on the simulation's hot paths use `Fetch_RTTI()` or the exact locomotor type instead of `dynamic_cast`: `Is_Foot`, the `As_...Class` casts, the occupier loop of the jumpjet cloak shimmer, the jumpjet and teleport locomotor tests, and the building test in `What_Weapon_Should_I_Use`. The C++ cast helpers took about 14.6% of the late-game benchmark's samples before and about 0.2% after. In three runs of each benchmark, `frame.logic` went from a mean of 7.08 ms (p95 22.2, worst 429) to 5.62 ms (p95 17.3, worst 333) in the late game, and from 1.03 ms (p95 2.26, worst 18.6) to 0.72 ms (p95 1.47, worst 10.7) in the large battle. A build configured with `-DOPENTS_RTTI_CROSSCHECK=ON` (and every Debug build) compares each replaced test with the `dynamic_cast` and counts the calls in `rtti_crosscheck.txt`. Over one late-game and one large-battle run it made about 330 million and 82 million comparisons, with no disagreement.

## Object removal broadcast

`Detach_This_From_All` has a `detach` frame phase and `detach calls`, `detach visits` and per-kind `detach` counters in the Perf lines. In `bench-mission-all02.txt` (ALL02UMD) a second holds about 260 broadcasts (121 animations, 64 bullets, 51 particles, 18 units, infantry, aircraft or buildings) and 394,000 `Detach` visits, which cost 0.17 ms per frame on average (p95 0.91 ms), 7% of logic. In `bench-bigmap-crossing.txt` (XMP22S8, one computer player) a second holds about 170 broadcasts and 201,000 visits, 0.035 ms per frame, 1% of logic. Bullets and particles cause most of the visits, because only animations have a short tracker of their own. A removal skips the holders that cannot name the removed object:

- An animation nobody holds. `AnimPtrTracker` lists every building, bullet and super weapon. An animation is named by one of them only after `AnimClass::Held` marked it, which every store of an animation pointer in those classes goes through (building animations and damage fires, the nuke warning, a bullet's next animation, the chrono placement marker, the drain animation). The mark remembers the object that stored the animation. The removal of an unmarked animation visits none of them, and the removal of one stored by a single object visits only that object, if it still exists. An animation stored by two different objects, and every loaded animation, visits them all.
- An object no animation stored. An animation names an object only after `AnimClass::Attach_To` or a warning marker stored it, which sets `ObjectClass::IsNamedByAnim`. The removal of an object without the mark calls no animation's `Detach`. The mark is never cleared, and every loaded object has it.
- Particle holders. A particle occupies no cell and names no object, so no removal calls a particle's `Detach`.
- A bullet or a particle. Units, infantry, aircraft, buildings, terrain objects and bullets have no member that can point at one, so their `Detach` is not called for it. The exception is a bullet of an interceptable type while the rules have an interceptor: units, infantry, aircraft, buildings and bullets are visited for it, because an interceptor targets such a bullet. A particle is held only by its own particle system, so the other systems are skipped for it; a particle without a system visits every system. Waves, alpha shapes, houses, teams and factories are still visited. The kind of each holder in `ObjectPtrTracker` is kept in a byte array beside it, read from the holder at the first removal that needs it, so a skipped holder is not read at all. Every addition to and removal from `ObjectPtrTracker` goes through `Track_Object_Holder` and `Untrack_Object_Holder`, which keep the array in step.
- The short holder list. The holders that are not units, infantry, aircraft, buildings, terrain objects, particles, bullets or animations are also kept in a second list, in tracker order. The removal of a particle, or of a bullet that no interceptor and no animation can name, walks that list alone instead of every holder. A holder whose constructor has not set its kind yet keeps the removal on the full walk.

`OPENYR_DETACH_CHECK=1` visits every skipped holder as well, compares its bytes before and after, and logs `DETACH CHECK DIFFERENCE` for a holder the visit changed; `2` also stops the game there. With the check on, every removal takes the full walk, and the short holder list is compared with the tracker at each removal. With the check on, the late-game benchmark made 130 million skipped visits and the full regress ran, with no difference, and the benchmark's game-state hashes are the same as before the skips.

## Referrer lists

A removal broadcast for an object visits every unit, soldier, aircraft and building, and for some objects every bullet and animation, to clear pointers to the object that leaves. Almost none of them hold one. The referrer lists name, for each object, the objects of those kinds that point at it. The broadcast for an object visits the listed holders in place of all of them.

**What keeps them.** A store to a pointer member that a `Detach` clears goes through `Set_Ref(holder, member, value)` (`referrers.h`), which takes the holder off the old object's list and puts it on the new one's. That covers the target and destination members (`TarCom`, `NavCom`, their suspended copies, the archive target, the attack-move target), radio links, the cell and cargo chain (`ObjectClass::Next`), the team chain, the links between two objects (mind control, spawn and slave owners, transporter, drain, bunker, airstrike, temporal, parasite, bomb, magnetron), a bullet's target and firer, an animation's object and bullet, and attached particle systems, waves and building lights. A list member (`NavQueue`, `RouteQueue`, building occupants, distributed-fire candidates, airstrike planes, the nodes of the capture, spawn and slave managers, Phobos effect invokers and sources) calls `Referrer_Added` and `Referrer_Removed` beside its own add and erase. A transport is listed for every passenger, not only the first one its hold points at, because losing a passenger changes its count. `ArchiveTarget` already had one setter, `TechnoClass::Assign_Archive_Target`.

**The broadcast.** `Detach_Listed_Holders` (`tracker.cpp`) tells three groups of the removal, merged into the order of their entries in `ObjectPtrTracker`, which is the order the walk tells them in: the short holder list (houses, teams, factories, particle systems, waves, alpha shapes), the listed holders of the numerous kinds, and the removed object itself, which the walk also visits. Each holder has an order number, `AbstractClass::HolderOrder`, that `Track_Object_Holder` gives out ascending, so two holders are put in tracker order by comparing two numbers, and `Untrack_Object_Holder` finds an entry with a binary search instead of a walk. The list is read again before each visit, not once at the start: a visit takes its holder off the list and can put another holder on it, and the walk would reach that one too. A holder that is not on the list holds no pointer to the object, so the walk's visit to it changes nothing and is left out. The same rules as before decide which kinds a removal visits at all ([Object removal broadcast](#object-removal-broadcast)).

The walk over every holder (`Walk_Object_Holders`) is still used in four cases:

- A visit added or removed a holder. The walk skips the entry after one that is removed under it, and it reaches an entry added behind it. The broadcast works out the index the walk would be at, from the order numbers of the entries removed during the visit, and lets the walk finish from the next entry. Under the detach check the walk compares that worked-out index with its own at every such visit and logs `DETACH CHECK DIFFERENCE` if they differ. In the whole regress suite only `campaign/win-all05.txt` had such visits, four of them, and the index was right each time; the timed scenes below had none.
- The lists are not whole: between the start of a load and the rebuild after it.
- `Delete_All_Objects` is clearing a scenario. The check does not cover those broadcasts.
- A switch asks for it. `OPENYR_REFERRER_WALK=1` walks and keeps no lists, which is the game as it was before the lists; a desync or a difference can be bisected with it. `OPENYR_REFERRER_WALK=2` walks and keeps the lists all the same. The detach check walks as well.

**Saves.** The lists are in two tables beside the objects (`referrers.cpp`), keyed by address and never walked for anything the game reads. They are not saved and not in the sync hash; the save revision is unchanged. A load stores pointers without `Set_Ref`, so `Load_Game` calls `Rebuild_Referrers` afterwards: it asks every object for its members through `Serialize` with `SaveStreamClass::Visit_Pointers`, which hands each pointer to a visitor. The audit described below reads the members the same way. `CargoClass::Holder`, the hold's owner, is the one new member; it is set in the constructor and not saved.

**The check.** With `OPENYR_DETACH_CHECK=1` (or `2`, which stops the game at a failure), or from the autotest step `detachlists on`, every broadcast for an object takes the walk, so each holder of the numerous kinds is visited, and the check compares the holder before and after: its own bytes, and the image its `Serialize` writes, which includes the lists and managers it owns. The list is read when the holder's turn comes, as the broadcast without the check reads it. A holder that changed without being on the removed object's list then is a missed pointer, one the broadcast without the check would not have visited: `DETACH LISTS MISSED` names the `Serialize` call of each member that pointed at the object. A listed holder that is no longer among the tracked holders logs `DETACH LISTS STALE`. Every 256 frames, and at the `detachlists` step, an audit reads every pointer the holders store, through the same visitor, and logs `DETACH LISTS UNLISTED` when a holder is not on the list of an object it points at. The audit finds a store that bypassed `Set_Ref` before the object is ever removed. It matters for more than that one pointer: when such a pointer is later cleared through `Set_Ref`, the holder's count on that list drops by one too many, and a second, properly stored pointer of the same holder to the same object loses its entry. `OPENYR_DETACH_CHECK_DEEP=N` compares the `Serialize` image at every Nth broadcast only, for a scene with many thousands of holders. `OPENYR_DETACH_CHECK_LOG=<file>` adds the run's totals to a file when the game ends, and the step `detachlists` logs them. Broadcasts made while a scenario is cleared, and those for a bullet or particle that already walk the short holder list, are not counted.

With the check on (measured 2026-12-06), the lists would make under 0.04% of the walk's visits to the numerous kinds in every scene, with no missed, stale or unlisted pointer: on the ETOTAL intro 8,862 removal broadcasts and 589 cloak broadcasts took 12.4 million walk visits against 3,110 list visits; on `coop_paradoxPVP` to frame 8,000 (image compared every 4th broadcast) 110,317 broadcasts took 410 million against 21,300; the whole regress suite (1,327 scripts) took 305 million against 66,000, with 265,133 audited pointers. Of the suite's scripts, 1,309 gave their recorded logs. Twelve wrote a hang report because the check held the main thread for five seconds or ran into their time limit, with the log otherwise the same, and six changed for reasons the check does not cause: the two tests of the lists themselves, two `save-mixed-units` scripts whose object checksum includes the wall clock, and two unrelated to the lists. The other holders (houses, teams, particle systems, waves, alpha shapes, factories) are not in the lists and stay on the walk.

The first run of `coop_paradoxPVP` missed 9 pointers by frame 2,000: reinforcements chained their members through `Next` without `Set_Ref`, the chain was later cleared through it, and members of one team lost the entry for their team link. The audit was added after that.

`tests/autotest/detach-lists-removals.txt` runs the check on a small battle with cloaking units, a loaded transport, mind control, spawned missiles, a chrono legionnaire, a terror drone and a quick save and load, and expects 0 missed, 0 stale and 0 unlisted. `tests/autotest/detach-lists-driven.txt` plays the same scene without the check, so the lists drive its broadcasts, and its state hashes are those of the checked run.

**Time.** Played with the lists, against the walk (`OPENYR_REFERRER_WALK=1`, the game as it was), at 1280x720 with `GpuRender=yes`, `GpuVoxels=no`, the frame limit off and no input, the `detach` phase took (ms a game frame, 2026-12-06 and 2026-12-07, quietest pair of runs):

What keeping the lists costs does not show between the two columns, so it is timed directly: `OPENYR_REFERRER_TIME=1` reads the clock around every call that changes a list (a store that changes a pointer, and each object that is deleted) and adds a `detach lists keeping` line to the `detachlists` report. On `coop_paradoxPVP` that was 1,297,845 calls and 404 ms to frame 8,000, at most 0.05 ms a frame against about 3 ms saved; on the ETOTAL intro 444,466 calls and 70 ms to frame 3,000, at most 0.023 ms a frame against about 0.2 ms saved. Both figures include the clock reads and the stores made while the map loads, so the cost in play is lower.

| Scene | Frames | `detach`, walk | `detach`, lists | Logic, walk | Logic, lists |
|---|---:|---:|---:|---:|---:|
| ETOTAL intro (Mental Omega) | 3,000 | 0.157 | 0.020 | 2.38 | 2.41 |
| Gedo `coop_paradoxPVP` | 8,000 | 2.20 | 0.23 | 14.35 | 11.93 |

The state hashes, one every 30 frames, are the same in every run of a scene (101 lines on the ETOTAL intro, 267 on `coop_paradoxPVP`). Other games ran during some runs, so logic time spreads widely between runs and only the `detach` phase compares cleanly. To frame 8,000 of `coop_paradoxPVP` the lists drove 110,297 broadcasts and made 88,022 visits to listed holders, where the walk made about 410 million to those kinds.

What is left in `detach` is the short holder list, which every broadcast still visits whole, and the bullet and particle removals that walk it alone. On `coop_paradoxPVP` from frame 100 to 1,500 the lists drove 9,469 broadcasts with 1.07 million visits, 9,507 of them to listed holders and the rest to the short list, which held 166 entries at frame 1,500 (116 for particle systems, 35 teams, 10 factories, 5 houses). While that map loads, the short list is far longer: 29,497 broadcasts made 160.7 million visits before frame 100. The `Detach` of a particle system, a wave, an alpha shape and a factory only clears members that name the object, so these kinds could be listed as well; their stores do not go through `Set_Ref` yet.

## Leaving a large mission

`Delete_All_Objects` deletes every object and type when the game exits, when a mission restarts, and before the next mission or a saved game loads. Each deletion goes through the [object removal broadcast](#object-removal-broadcast), so the cost grows with the square of the number of types. The Mental Omega Epsilon mission EMIGDAL has 2,966 triggers with 5,047 events and 14,792 actions, and 21,498 types in all. Of the 4.75 s from the quit line to the end of `Prog_End`, deleting the types took 4.46 s, most of it in visits to and from the trigger events and actions.

Measured from the `AUTOTEST quit` line at frame 1500 (`-Uncapped`, 1920x1080) to the end of the process, two runs of each:

| Map | Before | After |
|---|---|---|
| EMIGDAL (Mental Omega campaign) | 4.91 s, 4.90 s | 0.78 s, 0.79 s |
| XMP29U2 (stock skirmish) | 0.11 s, 0.11 s | 0.12 s, 0.10 s |

What the removal of a type or a trigger part visits now:

- Trigger events and actions are not in `AbstractTypePtrTracker`. The removal of a team type visits events and actions, and that of a trigger or tag type visits actions; no other type can be named by them.
- A trigger type no longer passes each removal on to its own events and actions, because they are visited from `EventActionPtrTracker` themselves.
- A trigger type deletes its own events and actions without a broadcast: only it and its own lists name them.
- Tag types, trigger types, animation types and tile sets have trackers of their own, visited only for the kinds of type their `Detach` can change anything for: a trigger type for the first two, an animation or weapon type for animation types, and a tile set or animation type for tile sets.
- While `Delete_All_Objects` deletes the types, the removal of a team, trigger or tag type visits the events and actions only if one of them named that type when the deletion of the types began.

What is deleted and the order of the deletions are the same as before. `OPENYR_DETACH_CHECK=2` visits every holder these rules skip and compares its bytes: on EMIGDAL, through a mission restart and the exit, it checked about 1.2 billion skipped visits and found no difference. The `trackers` autotest step checks that the trackers hold exactly the trigger types, tag types, events and actions, in `tests/campaign/restart-trackers.txt` and, with Mental Omega, `tests/autotest/mo-emigdal-restart-trackers.txt`, before and after a restart.

Of the 0.78 s left on EMIGDAL, deleting the types takes about 0.47 s, most of it for the trigger types (0.25 s) and the 2,392 team types (0.15 s), and deleting the units, buildings and bullets about 0.1 s.

## GPU pass fallbacks

With `GpuVoxels=yes`, a pass whose voxel layers do not fit the model texture is drawn in software after the GPU path has recorded it, so it costs both. On the Mental Omega mission ETOTAL at 3840x2160 about 330 voxel parts a pass needed 2.1 to 2.4 million voxels where the texture held 2,097,152, so every pass from about frame 1,300 was refused and walked its missing layers again: a frame took 71 ms at zoom 1.19 and about 88 ms at zoom 0.5, against about 21 and 29 ms with `GpuRender=no`. The texture now holds 8,388,608 voxels, a layer takes only its own voxels and not whole rows, and a refused pass is not walked again. The same run has no refused pass and takes about 9.7 and 17 ms a frame.

A map pass that holds a draw the GPU record cannot replay is drawn in software, and the `GPU_RENDER` line counts it under `fallback`, followed by the count of each reason: `target locked outside a blit` for a draw that wrote into the locked map view itself, `blit not described` for a blitter without `Describe`, `backend not running`, or the limit of the GPU pass that refused it (`waves`, `voxel part`, `transient vertices`, `area size`, `arena rows`, `arena size`, `ring size`, `not started`, `submit failed the pass before`). `OPENYR_GPU_WHY=1` logs, for one such pass in 150, a `GPU_WHY frame` line with the counts and up to 12 `GPU_WHY kind` lines: the call stack of a surface lock no recorded blit accounts for (kind 0) or of a blit whose blitter has no `Describe` (kind 1), as addresses relative to the module base, to look up in `OpenYRGame.map` at base 0x400000. `GPU_WHY blitter` names the blitter class. Two such draws were found this way on a large Mental Omega mission and now go to the GPU: the searchlight's depth glow lines, recorded as a light of the line's strength, and the rank insignia, drawn with `RLEBlitTransXlat`, which lacked `Describe`. A third was the flying text (the credits and damage numbers over objects), printed with `BitFontClass::Print` straight into the surface: on the Mental Omega mission STROPH three of four passes fell back for it. Each run of set glyph pixels is now recorded as a fill, and `GPU_RENDER` shows no fallback there. A fourth was the shadow of a shape without run-length rows, darkened by `BlitTransDarken`, which lacked `Describe` ([A large Gedo Edition battle](#a-large-gedo-edition-battle)). A fifth was the ion blast's shockwave, which `IonBlastClass::Draw_It` writes into the locked map view itself: Mental Omega's `MagneShakeWH` warhead shows 10 frames of it (`Ripple.Radius=10`), and on the mission EMIGDAL at the 3840x2160 view 10 to 140 of every 600 passes fell back for it. The shockwave is now recorded and drawn by the shader ([GPU_MAP.md](GPU_MAP.md#limits)), and the same run counts no fallback: with no input from frame 1,400 to 6,000 a draw takes 2.6 ms against 7.6 ms, and the game runs at 176 frames a second against 97 (three alternating runs each, other programs running; single runs 171 to 177 against 97).

A true-colour sprite ([TRUECOLOUR.md](TRUECOLOUR.md)) drawn in the map view also sends its whole pass to the software, because its blitter (`TrueColourBlitter` in `truecolour.cpp`) has no `Describe`. On ETOTAL at the 3840x2160 view, with PNG sheets for `SPHERE.SHP`, `PRISMHE1.SHP` and two other effects left in the game folder by a test, every pass from about frame 1,200 to 2,400 fell back: a draw took 28 to 32 ms against about 4 ms with the sheets removed, 20 to 22 ms of it in the software replay (`Replay` in `gpudraw.cpp`). Delete stray PNG sheets from a build folder before timing it.

## Zoomed out on a large Mental Omega mission

We measured the Mental Omega mission ETOTAL at 3840x2160 on 2026-11-18, revealed and zoomed as far out as the build then allowed (a 4500x2531 map view), from game frame 1,400 to 4,000 with no input, with `GpuRender=yes`, `RenderThread=yes`, `CloudShadows=yes` (removed since), Enhanced HDR highlights, `GpuVoxelSmooth=yes` and the frame limit off. A draw visited about 2,940 objects, recorded about 2,100 blits and 520 voxel parts, and drew one GPU pass, with no pass drawn in software. Before the changes below, a draw took 8.8 ms with `GpuVoxels=yes` and 6.0 ms with `GpuVoxels=no`: recording the objects (`draw.objects`) took 3.8 and 3.6 ms, submitting the GPU pass at the present 2.6 and 1.2 ms, reading the emissive mask of the map view 0.96 ms (`yes` only) and the background pass about 0.5 ms. The GPU took about 3 ms a frame with `GpuVoxels=yes` and 1.6 ms without (`present.gputime`).

Most of the work that grows with the pixels of the view was the emissive mask, which HDR highlights keep. The map view's mask is 7,680 bytes wide, the size its surface was made for, while the zoomed view uses 4,500 of them. A row was marked as possibly holding a value until a clear covered the whole row, so after the first frame every row counted as lit. Each pass then cleared all 11 MB, every shape cleared the mask under each of its rows, and the GPU pass compared all 11 MB and sent every changed row whole, about 5 MB a draw. Five changes, none of which changes a pixel, fixed this:

- Lit columns. Each lit row of an emissive mask keeps the range of columns that may hold a value. A clear that covers that range unlights the row, and a clear of a lit row writes only that range.
- Clears that change nothing. A shape drawn with an emissive strength of zero clears the mask under it only in rows whose lit columns overlap it and hold a value there.
- Faster compares. Rows of the mask and of the map picture are compared 64 bytes at a time where the processor allows (`Bytes_Equal` and `Bytes_Are_Zero`, declared in `tilediff.h`). The earlier 32-bit build's inlined `memcmp` compared 4 bytes at a time.
- Mask tiles. The GPU pass's emissive mask is compared in tiles of 32 by 16 pixels and only the changed tiles go up ([GPU_MAP.md](GPU_MAP.md#uploads)). Upload bytes fell from 5.2 MB to 1.7 MB a draw.
- Joined draws. Neighbouring blit quads that share a blend state are drawn in one draw call. No such quad tests or writes depth or stencil, and quads in one draw blend in their order.

Window shots at three zooms (4500x2531, 3840x2160 and 1920x1080 map views) and `drawdigest 2` logs on ETOTAL and on a stock skirmish, in both drawing modes, with `GpuVoxels` and the render thread on and off, differ from the build before only in the few blocks where two runs of that build differ; with `GpuRender` on the ETOTAL map digests match draw for draw.

Measured on ETOTAL at 3840x2160 with the settings above, from game frame 60 to 4,000 with no input (the mission's opening scene holds a 1600x900 view to about frame 1,300), three alternating runs of each without the frame limit and one with it, ms a draw unless marked:

| Map view, `GpuVoxels` | Draw avg before | after | p95 before | after | Upload a draw before | after | Drawn a second, limit on, before | after |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840x2160, yes | 8.3 | 5.8 | 12.1 | 8.0 | 3.0 MB | 1.1 MB | 115 | 144 |
| 3840x2160, no | 5.2 | 4.0 | 6.5 | 5.4 | 1.3 MB | 1.3 MB | 163 | 171 |
| 2560x1440, yes | 3.3 | 2.9 | 4.8 | 4.6 | 1.5 MB | 0.8 MB | | |
| 2560x1440, no | 2.3 | 2.1 | 3.7 | 3.1 | 0.9 MB | 0.9 MB | | |

The 2560x1440 rows are two runs each. Other games ran on the computer during some runs, and the runs of one setting spread by up to 2 ms. With the frame limit on, the game held 44 to 45 frames a second in all runs; the hidden test window does not wait for the display, so the drawn rate is not what a visible window shows. `present.gputime` did not fall with the frame limit on or at 3840x2160, and rose from 3.3 to 5.0 ms in the unlimited runs at the 4500x2531 view; the cause is not known.

## GPU voxels at a 4K map view

On the ETOTAL intro at a 3840x2160 map view, `GpuVoxels=yes` drew 89 pictures a second and `GpuVoxels=no` 121. A
picture submitted 1,196 draw calls and 30.6 million vertices for 384 voxel parts, 499 of the calls to draw every layer
a second time into the emissive mask, and the pass changed between quads and voxel draws about 490 times.
[GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md#cost-at-a-4k-view-done) has the breakdown and the four changes: the mask
reads the highlights from an attachment of the scene, a layer that stands still is drawn from the voxels that show, a
part's layers go out in one draw, and the pass draws its blits in runs of one state. None changes a pixel.

Three runs of each, taken in turns, with no other game running:

| Map view, `GpuVoxels` | Pictures a second before | after | `draw.total` before | after | `present.gputime` before | after |
|---|---:|---:|---:|---:|---:|---:|
| 3840x2160, yes | 89.0 | 127.6 | 5.08 ms | 3.59 ms | 4.22 ms | 2.08 ms |
| 3840x2160, no | 121.1 | 121.2 | 4.00 ms | 4.00 ms | 2.22 ms | 1.86 ms |
| 2560x1440, yes | 161.7 | 200.6 | 2.79 ms | 2.16 ms | 2.38 ms | 1.80 ms |
| 2560x1440, no | 214.4 | 208.9 | 1.93 ms | 2.01 ms | 0.71 ms | 0.92 ms |

The `GpuVoxels=no` figures before are one run. `present.gputime` is bgfx's time between two GPU timestamps and
moved by up to 1.2 ms between runs of one setting here.

## What a pass sends

On ETOTAL at the 3840x2160 view a present took about 1.5 ms, and about a quarter of it went to work the pass before had already done. Six changes, none of which changes a pixel, took the present to about 1.2 ms and the draw from 3.7 to 3.2 ms with `GpuVoxels=yes`.

A sampling profiler and counters in the recorder found these costs in one pass of the build before (2026-12-04, `GpuVoxels=yes`): copying the pass's blit pixels into the index texture (`Fill_Index`, 13% of the present, about 600 KB a pass, 420 KB of it the 13 spot lights' 256 by 128 shapes copied whole); the translator and lighting remap stacks (about 3% of the present, 190 KB and 131 KB built, copied and sent every pass); the shape atlas, emptied once or twice in 100 passes with `GpuVoxels=no`; `Prep_Key_Hash` (about 6% of the draw without the present); `GetWriteWatch` and `ResetWriteWatch` for the depth, alpha and tile stores (about 7% of the present); and comparing the frame with the presenter's copy (`TileDiffClass::Compare`, 4.5% of the present).

The changes:

- Light shapes in the atlas. A spot light's blit reads its shape from the shape atlas ([GPU_MAP.md](GPU_MAP.md#limits)), which then held 8 MB and holds 16 MB [now](#pictures-past-eight-megabytes). With the larger atlas a pass can hold 8,388,608 bytes of blit pixels outside it, where it held 12,582,912.
- Kept translator stacks. The stacks stay from pass to pass and go up only when they gain a table ([GPU_MAP.md](GPU_MAP.md#limits)).
- Key hash. `Prep_Key_Hash` hashes the key four bytes at a time in two 32-bit halves. The key is still compared byte for byte when it is found.
- Layer lists. `GpuVoxel_Submit` fills the per-part layer lists of the pass before instead of allocating about 390 lists a pass.
- Write watch. `WriteWatch_Take` lists and resets the written pages in one `GetWriteWatch` call when it resets every page, and keeps its page list between calls.
- Row eighths. The copy to the visible surface names the eighths of each row it wrote (`Tile_Row_Eighths` in `tilediff.h`), and the presenter's compare reads only those. A row the copy did not name in full used to be compared whole.

ETOTAL at 3840x2160, `GpuRender=yes`, `ZoomOutView=4K`, no input, no frame limit, no dev mode, game frames 1,400 to 4,000, three alternating runs of each build (means; other games ran beside five of the twelve runs, so the pair that ran alone is given too):

| Map view, `GpuVoxels` | Frames a second before | after | `draw.total` before | after | `present.total` before | after |
|---|---:|---:|---:|---:|---:|---:|
| 3840x2160, yes | 132.7 | 142.7 | 3.73 | 3.23 | 1.54 | 1.19 |
| 3840x2160, no | 122.7 | 128.2 | 4.31 | 3.93 | 1.58 | 1.20 |
| 3840x2160, yes, the pair that ran alone | 134.1 | 147.6 | 3.68 | 3.14 | 1.52 | 1.15 |
| 2560x1440, yes, one pair | 169.9 | 175.1 | 2.21 | 2.07 | 0.85 | 0.77 |

The frames a second also follow the game logic, about 3.4 to 3.9 ms a frame in these runs, which none of the changes touch.

The pictures are the same: the map digests (`drawdigest 2`) of all 3,500 draws of ETOTAL from the mission start are equal before and after, with `GpuVoxels` yes and no, and `uploadverify 1` checked 10,575 texture updates of that run against the picture with no mismatch. Window shots differ only in the three 16 by 16 blocks where two runs of one build differ, and in the message text, where a slower run has dropped one more line (a message leaves after a time on the clock).

### A large Gedo Edition battle

The Gedo Edition co-op map `coop_paradoxPVP`, every seat filled, no input, at the same 3840x2160 view, runs at about 32 frames a second from game frame 1,500 to 4,000: the game logic takes about 20 ms a frame and a draw about 11 ms. Its draw showed two costs that ETOTAL does not:

- Passes drawn in software. Three to five passes in 100 fell back to the software ([GPU pass fallbacks](#gpu-pass-fallbacks)), because the darkening blitter of a shape without run-length rows (`BlitTransDarken`, the shadow of such a shape) had no `Describe`. A fallback renders every voxel part of the pass in software and replays the record, which took about 20% of the draw outside the present. The blitter now describes itself as its run-length twin does, and the `blitdescribe` unit test holds the two to the same description.
- Visible sets. In a battle the vehicles keep turning, so about 3.5 visible sets a pass were made ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md)), and each walked its layer and removed the hidden voxels again: about 27% of the present. The walk of a layer is now kept by its model key after the first set made from it, up to 4,194,304 voxels in all, and forgotten when the model texture is emptied.

Measured 2026-12-04 in the sampling build, the two changes took thread processor cycles a draw from frame 1,400 to 4,000 from 38.0 to 24.6 million for `draw.total` and from 12.9 to 8.2 million for `present.total`. In one pair of plain runs with the same load (the game logic took 14.0 and 13.6 ms a frame), a draw took 7.8 ms before and 5.1 ms after, of which the present 2.7 and 1.8 ms, and the game ran at 40 and 43 frames a second. A second pair ran beside other games and compares nothing.

The co-op map `coop_awither` is light at this view: a draw takes about 2.0 ms and the game holds its 45 frames a second.

### Kept copies compared only after a change

After the six changes a pass still compared every kept copy with its source once: each translator table and lighting remap a blit draws through, and each spot light shape in view. On ETOTAL at the 3840x2160 view with `GpuVoxels=yes`, game frames 1,400 to 6,000, that was 166 KB of translator rows, 174 KB of remaps and 34 KB of light shapes a pass (one light in view; 32,768 bytes for each further light), against about 290 KB uploaded in all.

The writers of those tables now count their changes, and a pass compares a copy only when the count has moved ([GPU_MAP.md](GPU_MAP.md#kept-copies)). The count moved 0.02 times a pass in that run, and the compares fell to under 100 bytes a pass. Building the translator stacks (`Build_Translator_Stacks`) took about 190,000 processor cycles a pass before and 53,000 after; that is about 0.03 ms of a draw of about 2.6 ms, less than two runs of one build differ by, so the frames a second do not show it (one pair with no other game: 120.3 and 120.8 frames a second on ETOTAL with `GpuVoxels=yes`). The bytes uploaded a draw are unchanged, since the kept copies were already not sent: 287 KB on ETOTAL with `GpuVoxels=yes` and 431 KB with `no`, 865 to 870 KB on Epsilon 24 (EMIGDAL) and 278 KB on the Gedo Edition map `coop_paradoxPVP`, all at the 3840x2160 view. The game state hashes are equal before and after on all three.

The pictures are the same: the map digests (`drawdigest 2`) of 3,500 draws of ETOTAL and of 3,000 draws of a stock skirmish on XMP29U2 are equal before and after, with `GpuVoxels` yes and no. With `OPENYR_UPLOAD_CHECK=1`, which compares every copy in every pass, ETOTAL to frame 6,000, Epsilon 24 (EMIGDAL) and the stock battle on XMP04T8 logged no changed copy. A build with the count left out of `ConvertClass` and `LightConvertClass` logged three on ETOTAL and six in `tests/autotest/kept-tables-check.txt`, so the check finds a writer that does not count.

### What is left in a present

This is how the present stood before voxel blits shared draw calls (`GpuVoxelBatching`,
[Shared draws for voxel blits](GPU_DIRECT_VOXELS.md#shared-draws-for-voxel-blits-done)).
After the six changes the present of ETOTAL spent about half its time in bgfx and Direct3D: a pass made about 400 draw calls for its voxel blits, one for each blit, and each sets its own textures and uniforms. A shadow blit takes a stencil value of its own so that it darkens a pixel once, so shadows can share a draw only where their rectangles do not touch.

Smaller costs that remain (2026-12-04): ordering the blits (`Gpu_Blit_Order`, about 4% of the present) and the vertices of the blit quads (about 630 KB written and copied a pass, a quad for every blit including the voxel blits that draw none). [PERF_REWORKS.md](PERF_REWORKS.md) has the current split of a frame.

## The object walk on a large Mental Omega mission

Most of the time `Tactical::Draw_Objects` (`draw.objects`) takes on ETOTAL goes to drawing the objects in view; the objects out of view cost about 0.15 ms a draw. We measured this with the mission not revealed, from game frame 1,320 to 4,000 with no input, `GpuRender=yes` and `GpuVoxels=yes`, in a build with a processor-cycle timer around each step of each object and a sampling profiler that recorded the function and its callers about once a millisecond inside the walk. An object is in view when its centre is, in the edge band when only the band `Coord_To_Pixel` adds around the view takes it, and out of view otherwise. The counts are the same in every run.

| Objects | 3840x2160 view: count | ms a draw | µs an object | 2560x1440 view: count | ms a draw |
|---|---:|---:|---:|---:|---:|
| Vehicles in view | 206 | 1.2 to 1.5 | 5.7 to 7.2 | 110 | 0.58 |
| Animations in view | 298 | 0.77 to 0.98 | 2.6 to 3.3 | 175 | 0.42 |
| Soldiers in view | 261 | 0.57 to 0.73 | 2.2 to 2.8 | 169 | 0.33 |
| Building lights in view | 13 | 0.13 to 0.16 | 10 to 12 | | |
| Structures in view (their extras; the body is drawn by the background pass) | 217 | 0.10 to 0.12 | 0.5 | | |
| Everything in view | 1,009 | 2.7 to 3.5 | | 579 | 1.45 |
| Everything in the edge band | 213 | 0.30 to 0.37 | 1.4 to 1.7 | 239 | 0.32 |
| Everything out of view | 1,801 | 0.14 to 0.16 | 0.08 | 2,205 | 0.14 |
| Selection marks, health bars and pips (`Draw_Post_Render`) | | 0.10 to 0.14 | | | 0.06 |
| Walk, with the timers | 3,023 | 3.6 to 4.5 | | 3,023 | 2.2 |

An object out of view costs the layer loop, for vehicles, soldiers and aircraft a fog look-up and a `Destination_Coord` call whose result is discarded, and one `Coord_To_Pixel`; animations and structures also enter their `Render`, which returns at its own view test. A spatial index over the layers would save at most that 0.15 ms, so we did not build one. The ground layer's sort is a single pass of the game logic each game frame, not part of the draw.

Inside the walk at the 3840x2160 view (2026-11-18, profiler) about 21% went to clearing emissive values under shapes, 19 to 21% to walking shapes for the GPU recorder, 17 to 18% to recording blits and voxel parts, about 20% to the screen position and depth of each object, 4% to voxel draw matrices and 1.4% to fog and shroud look-ups.

The emissive values under a drawn shape are mostly set

- Emissive rows. `Emissive_RLE_Row` indexes the mask, depth and depth-shape entries of a row directly when the row's depth entries do not run past the end of the depth buffer, instead of testing for that wrap at every pixel. A draw with strength zero skips the depth test where the value is already zero, since it would write zero over zero. The function's share of the walk fell from about 10.7% to 8.9%, about 0.08 ms a draw.

With `GpuVoxels=no`, the `voxels` phase takes about 1.2 ms a draw at the 3840x2160 view. About 4 voxel bodies a draw are drawn without the cache, and all of them are of one Mental Omega vehicle type that sets `DisableVoxelCache=yes`, which gamemd honours too; every other body was found in the cache or added to it, with about 0.2 misses a draw.

The change gave the same pictures as the build before it (window shots at three views and `drawdigest 2` on ETOTAL and the stock skirmish XMP29U2, both drawing modes, `GpuVoxels` and the render thread on and off). Two runs of the build before the change already differ in the same 16 by 16 blocks every time: on ETOTAL in three blocks along the base of one structure at the 3840x2160 view (40 to 85 pixels, brightness steps of up to about 50), and on the skirmish in four to nine blocks around small objects in a town. With `GpuRender` on the ETOTAL map digests matched draw for draw across all runs, so there the run-to-run difference arises after the map is recorded; its cause is not known. The skirmish's map digests differ between any two runs from the second frame they log, which fits a draw between two game frames placing moving objects part way by the clock; the window shots are drawn at the game frame itself. The game state hashes matched in all runs.

The timed runs (three alternating runs of each build, one to seven other games on the computer) spread by up to 4 ms a draw, far more than the change: the quietest run of each setting gave 5.8 and 5.3 ms (3840x2160, `GpuVoxels=yes`, before and after), 4.0 and 4.2 ms (`GpuVoxels=no`), 3.3 and 3.1 ms and 2.1 and 1.8 ms at 2560x1440. The profiler share above is the measure of the change.

### The emissive mask on the GPU

A pass the GPU draws now lists its writes to the emissive mask, and the GPU makes them when it needs the mask ([EMISSIVE_MASK.md](EMISSIVE_MASK.md#writes-of-a-pass-the-gpu-draws)). This also covers the copy and the mark under turret composites, which are now two list entries. At the 3840x2160 view with `GpuVoxels=yes`, the emissive mask's share of the walk fell from 19 to 20% to under 1%, and the walk, timed in the profiling build from frame 1,700, from 2.4 to 2.8 ms to 1.7 to 2.1 ms a draw. With `GpuVoxels=no` the share fell from about 3.7% to 1.3%, and the walk from 2.5 to 2.7 ms to 2.3 to 2.5 ms; there the software voxels take about 40% of the walk.

In plain runs (three of each build alternating, up to three other games and 3 to 22 build processes running), the draw fell from 4.95 to 3.79 ms (`draw.objects` 2.59 to 2.09 ms) at 3840x2160 with `GpuVoxels=yes`, and from 2.67 to 2.53 ms at 2560x1440; without `GpuVoxels` it fell from 3.61 to 3.43 ms and from 1.91 to 1.63 ms. One run at 2560x1440 with `GpuVoxels=yes` after the change took 3.97 ms; the other two took 1.88 and 1.73 ms.

The change gave the same pictures as the build before it, checked as for the emissive rows above and also with `Bloom` on and off, `HDRHighlights` Classic and Enhanced, and `EmissiveDebugView` on. The `maskcheck` step found no differing list and no differing GPU mask on ETOTAL across the 3840x2160, 2560x1440 and 1920x1080 views and the zoom changes between them, and on the skirmish.

After the change the screen position and depth of each object take about 28% of the walk and are worked out again every draw although most objects did not move; a cache of them did not pay ([Screen position and depth](#screen-position-and-depth)). The GPU recorder's look-up of each shape in the atlas takes about 5%, most of it comparing the shape's rows with the copy kept from when it was decoded, once a pass; comparing the rows with `Bytes_Equal` instead of the inlined `std::memcmp` did not help, since the rows are short.

### Screen position and depth

We tried caching each object's depth adjustment between draws and did not keep it: on ETOTAL at the 3840x2160 view (2026-11-18, `GpuRender=yes`, `GpuVoxels=yes`, no input, the mission not revealed) the only cache we could prove correct made the walk slower. With a processor-cycle timer around each function, `Get_Z_Adjust` (with the bridge, tunnel and cliff fudges it calls) took about 8% of the walk in 740 calls a draw, `Coord_To_Pixel` about 2% in 4,300 calls once the timers' own cost is taken off, and the ground height, height above ground and depth gradient (`CellClass::Get_Height`, `Get_Height_AGL`, `Get_Z_Gradient`) 1 to 3% in 3,400 calls. `Coord_To_Pixel` is a few multiplications, and a cache look-up costs as much. The profiler's 28% also counted samples of the callers around these functions. That leaves the depth adjustment, whose inputs are:

| Objects | Screen position | Depth adjustment |
|---|---|---|
| Structures | Centre coordinate and the view's scroll | `Height` and the type's turret or barrel `ZAdjust`: a few instructions |
| Terrain objects | Position | None; a still one only gets its pre-render hook in the walk |
| Animations, particles, bullets | Own coordinate (an animation attached to an object follows it) | None |
| Vehicles, soldiers, aircraft | Position, plus the blend back toward the previous frame's position between game frames (`RenderPrevCoord`, `RenderBlend`) | The locomotor's `Z_Adjust` (zero except the tunnel locomotor, which reads its dig timer and sets `IsUnderground`); the height and cell of the position; the eight-way facing, which between game frames is drawn part way back toward the previous frame's; `IsOnBridge`; for the own cell and up to 14 cells around it the ramp, a rock overlay, the tile type and subtile (the tile's pixel height), `IsOvershadowed`, `IsUnderBridge`, `WasUnderBridge`, `IsBridgeEastWest`, `Height` and the tunnel; a tethered vehicle's contact structure and its mission; the structure in a harvester's cell; the structure a vehicle is bunkered in |

Of the 740 calls a draw, about 190 repeat a call for the same object in the same draw (a voxel vehicle's body, turret and shadow each ask), about 505 are for an object with the same position and facing as at its previous draw, which always gave the same value, and about 18 are for an object that moved or is new.

A cache that holds across game frames needs those cell values in its key. Reading and comparing them for 15 cells took 1,700 to 2,000 cycles a call, about twice the 900 cycles of working the value out, because most of that work is the same cell reads. Keeping a map-wide change count instead would need every write to those cell fields to count: there are about 300 such assignments in the code, not counting the height, and ore growth changes overlays all the time.

A cache that holds for one game frame needs no cell values, since the cells change only in game logic. It needs the position and facing in its key all the same. A checking mode that worked every cached value out again found 23,560 differences in 6.3 million hits with a key of the game frame alone: the facing is drawn part way back between frames, and `AircraftClass::Draw_It` lowers the aircraft to the ground for its voxel shadow and raises it again, so one draw asks at two heights. With the game frame, position and facing in the key and the tunnel locomotor left out, a run with the frame limit had 6.6 million hits and no difference. A shipped version would also have had to clear the cache when the draws between two game frames take player input.

The same build with the cache switched on and off (two alternating runs each) had a walk of 7.44 and 7.59 million cycles a draw without it and 7.56 and 7.71 with it, with no frame limit, where one draw is made a game frame and only the repeats within one draw hit the cache, so the facing that the key needs costs more than they save. With the frame limit on (about 3.3 draws a game frame) the walk was about 6% shorter (8.08 and 8.03 against 7.47 and 7.63), but the gain depends on how many draws fit in a game frame, and the hidden test window draws more of them than a window that waits for the display.

Two changes need no cache, and we made both:

- One value for a vehicle's blits. `UnitClass::Unit_Draw_Voxel` opens a `ZAdjustOnceScope`, and the blits of its shadow, hull, turret, barrel and turret composite read the adjustment through `TechnoClass::Draw_Z_Adjust`, which works it out on the first call and repeats it. Aircraft do not use the scope: `AircraftClass::Draw_It` lowers the aircraft for its shadow, so the shadow and the body ask at different heights, and each asks once anyway.
- A cheaper `FootClass::Get_Z_Adjust`. `MapClass::operator[]` for a cell is now inline, with the off-map scratch cell in `Off_Map_Cell`, so the 30 look-ups no longer call out. `Is_Z_Fudge_Bridge` runs once and is passed to `Get_Z_Fudge_Column(bool)`, and `TechnoClass::Get_Z_Adjust` reads the facing once instead of ten times.

Both changes leave every value as it was. During development a check ran the old code beside the new on every call, and a sweep also evaluated both at eight other cells of the map for each call: the shared value against a fresh one over 7.7 million checks (ETOTAL and several hundred regress script runs, with bridges, cliffs and aircraft), and the new function against the old over 22 million calls and 9.2 million swept cells, with no mismatch. No tunnel fudge came up in either, so the tunnel path is covered only by it being unchanged apart from the inline look-up. The check is not kept in the tree. `Get_Z_Adjust` calls fell from 758 to 564 a draw and its time by about 35% (from about 9.1% of the walk to about 6%); the walk itself varies by about 8% between runs of one build, more than the 0.25 million cycles saved, so its total did not measurably change.

## Main-thread costs outside the voxels

We looked for small costs on the main thread outside voxel drawing on 2026-11-28 with a sampling profiler that tagged each sample with the part of the frame it fell in. The scenes were ETOTAL from game frame 1,400 to 4,000 with no input at the 3840x2160 view (`ZoomOutView=4K`) and at the 2560x1440 view, and the two skirmish benchmarks on XMP08T2 and XMP04T8 ([Benchmark](#benchmark)), with `GpuRender=yes`, no frame limit, a 3840x2160 window and the automatic interface scale. The skirmish benchmarks run at 800 to 1,150 frames a second, with logic of 0.2 to 0.4 ms and a draw of 0.6 to 0.7 ms, so ETOTAL decides what is worth changing. There a game frame's logic takes about 3.4 to 3.8 ms, and at the 3840x2160 view a draw takes 4.4 ms with `GpuVoxels=no` and 5.5 ms with `yes`, of which the present is 1.5 and 3.1 ms.

At the 3840x2160 view the profiler found these costs outside the voxels and the GPU map pass. In logic, as shares of `frame.logic`: the ring scans of the target search (`Scan_Threats_Ring`, 9%), the removal broadcast (4%), casts in `FootClass::AI` and `Evaluate_Cell` (2.5%), and the walks of `HouseClass::Battery_Affects`, `HouseClass::Is_Being_Drained` and `BuildingClass::Overpowerer_Count` (2%, 1.3% and 1.2%). In the draw, as shares of `draw.total` without the present: message text (5 to 10%), the true-colour sheet look-up of each shape (3%), the psychic detector lines (2 to 4%), the two modern HUD icon checks of each draw (1.5 to 2.5%), the GPU recorder's atlas look-up of each shape (3 to 4%) and health bars, pips and selection marks (2.5 to 3%). The present's own time goes mostly to bgfx (draw submission and state hashing) and to the GPU map pass's stores. The logic costs are in [Game logic on large missions](#game-logic-on-large-missions-december-2026). Three draw costs were fixed here, and each change leaves every picture and the game state as they were:

- Sheet records. Each shape keeps a pointer to its true-colour sheet record, found once, instead of making an upper-case copy of its file name and hashing it on every draw. Records are never removed, so the pointer stays valid; a shape noted again starts without one. `tests/autotest/truecolour-record-cache.txt` reports a PNG-only HUD icon and a plain shape before and after the interface has drawn them.
- Psychic detectors. `Tactical::Draw_Psychic_Lines` lists the player's working detectors once per draw and returns at once when there are none, instead of testing every structure for every enemy soldier and vehicle. `Is_Psychic_Seen` gives the same answer as before. The `psychiclines` autotest step logs how many order lines the last draw showed, and `tests/autotest/psychic-sensor-orders.txt` expects 0 before the orders and 2 after them.
- Glyph runs. `BitFontClass::Draw_Glyph` clips the rows and columns once per glyph and walks each row by runs, skipping empty bytes (`For_Each_Glyph_Run` in `bitfont.h`), instead of testing the clip and the bit of every column. The `bitfontcontract` unit test compares the runs with a column-by-column walk for 400 rows and every clip.

Three alternating runs of the build before and after for each setting, with no other game running: `fx` fell from about 0.08 to 0.01 ms a draw and `ui` from about 0.23 to 0.18 ms in every ETOTAL run, and `draw.total` from 4.40 to 4.17 ms (ETOTAL, 3840x2160 view, `GpuVoxels=no`) and from 5.47 to 5.17 ms (`yes`). The frame rates follow the logic, which none of the changes touch and which varied between runs by up to 0.5 ms.

Window shots of ETOTAL at frames 400, 900, 1,500, 2,500 and 3,500 and of the psychic sensor test with its order lines on screen differ from the build before only in blocks where two runs of that build differ too (on ETOTAL at the base of one structure, in the psychic test in the radar's opening animation, which follows the clock); the GPU map digests of all 3,500 ETOTAL draws match.

Still open (2026-11-28): message text costs about 0.15 ms a draw, most of it drawing every glyph again each frame, which keeping each message's drawn rows would save; the atlas look-up of each shape (0.15 ms) is the GPU recorder's, in `gpudraw.cpp`; and the two HUD icon checks of each draw (0.08 ms) could compare the icon's file name instead of looking the file up, if a MIX change is shown to always set the icons again.

## Target scans

`TechnoClass::Passes_Before_Disguise_Roll` ran the weapon selection and `Can_Fire` first for every candidate, 111,000 times a second in the large battle, although most candidates fail a cheap test such as the type mask or the owner. The fire test now runs after every other rejection in that function, and the type mask test runs right after the limbo and strength test. Every test involved only reads (the fire test, the weapon choice, the line of fire, the range and the capture and parasite checks draw no random number and assign nothing), so the targets chosen and the random draws are the same. In the large battle `frame.threat` fell from about 0.82 to about 0.08 ms a game frame and weapon selects from 111,000 to about 600 a second (2026-11-08). A shadow build that ran the old order beside the new one on 12.6 million candidates of the 7200-frame large battle found no mismatch; it is not kept in the tree.

A map-wide scan (a hunt order) visits every object on the ground. In the late-game benchmark (7 computer houses, 1,519 objects) 30,588 such scans visited 29.3 million objects in three minutes. About 68% failed the movement zone test, 16% passed every test and cost about 3,000 cycles each, and the rest failed a cheaper test. The zone test now runs right after the limbo and type tests, so most rejected objects are not read any further. The distance to a candidate is measured only when the scan has a range limit, which a map-wide scan does not. The weapon choice made against a candidate by the rejection tests is handed to `Target_Threat` and not made again, and the bridge test in `Passes_After_Disguise_Roll` reads the two cells only when the two objects differ on a bridge. Every moved test only reads, so the targets chosen and the random draws are the same (a shadow build compared 44.4 million candidates in the late-game benchmark and 12.8 million in the large battle with no mismatch; it is not kept in the tree). In the late-game benchmark, mean `frame.threat` fell from about 0.95 to 0.85 ms, the worst frame from 207 to 180 ms, and weapon selects from 163,000 to 136,000 a second (two runs each).

## Document-drawn HUD

`HudFramework=yes` keeps one RmlUi document on screen for the whole match ([INGAME_UI.md](INGAME_UI.md#document-drawn-hud-trial)). Two phases time its cost: `frame.ui` is `UIShell.Tick`, which holds the HUD data update and RmlUi's two update passes, and `present.ui` is `UIShell.Render_Overlay` inside a present. The counter `hud changes` counts the interface passes after which the document showed a changed value, and `ui upload bytes` and `ui uploads` count the bytes and the texture creations and updates the documents sent to the GPU.

Measured on the superweapon timers (two ready weapons and a mission timer) in a skirmish, at 1920x1080 and 3840x2160, three alternating runs of each setting, with no other game running. Medians:

| Size | Pacing | `HudFramework` | Game frames/s | `frame.ui` ms | `present.ui` ms | `draw.total` ms |
|---|---|---|---|---|---|---|
| 1080 | 60 fps cap | no / yes | 60 / 60 | 0 / 0.013 | 0 / 0.000 | 0.29 / 0.25 |
| 2160 | 60 fps cap | no / yes | 60 / 60 | 0 / 0.022 | 0 / 0.001 | 0.33 / 0.30 |
| 1080 | uncapped | no / yes | 245 / 244 | 0 / 0.010 | 0 / 0.000 | 3.85 / 3.89 |
| 2160 | uncapped | no / yes | 249 / 245 | 0 / 0.011 | 0 / 0.000 | 3.58 / 3.77 |

The two update and render calls cost under 0.03 ms a frame. Capped, the game frame rate, the 120 presents a second and the draw time are the same with and without the document. Uncapped, the first version of the document lost 11 percent of the game frame rate (245 to 218 at 1080). The cause was marking the overlay changed during the interface pass at the start of the frame: the message pump then presented the old picture before the draw, and that present waited for the display. The draw now marks the overlay (`UIHudClass::Present_Changes`), so the present that shows a change is the draw's own. After that the uncapped rate is within 1.5 percent (medians of three runs, ranges 243.6 to 244.0 against 244.7 to 247.2 at 1080, and 245.1 to 248.5 against 249.0 to 251.1 at 2160). Skipping the document's context update, its render or its overlay pass, or hiding it, did not change the loss; skipping the overlay mark removed it.

With every converted element on (the timers, the ShowFPS counts with the frame graph, and the command bar; `tests/autotest/hud-converted-perf.txt`), uncapped, three alternating runs of each setting, medians of the game frames a second in the Perf lines:

| Size | `HudFramework` | Game frames/s | Loss |
|---|---|---|---|
| 1080 | no / yes | 244 / 243 | 0.4 percent |
| 2160 | no / yes | 244.5 / 242 | 1.0 percent |

The HUD document does not force a present. It is not counted as an open screen, so `UIShell::Tick` does not mark the overlay changed because it is visible; only a changed value does, and then at the draw (about two passes per game second with the timers). A present that happens for another reason still runs RmlUi's render, which the document makes about 0.001 ms.

### Build panel document

With the build panel document as well (`tests/autotest/hud-panel-perf.txt`: a skirmish in which the player builds GIs and tanks the whole time, so the cameo grid's countdown shading changes every game frame), uncapped, six alternating runs of each setting over two sessions, with one or two other games running on the machine. Medians of the game frames a second in the Perf lines and of the phase averages:

| Size | `HudFramework` | Game frames/s | `frame.ui` ms | `draw.ui` ms | `present.ui` ms |
|---|---|---|---|---|---|
| 1080 | no / yes | 259 / 255.5 | 0 / 0.07 | 0.09 / 0.115 | 0 / 0.04 |
| 2160 | no / yes | 253.5 / 251.5 | 0 / 0.06 | 0.09 / 0.11 | 0 / 0.03 |

The loss is 1.4 percent at 1080 and 0.8 percent at 2160, inside the run-to-run spread (252 to 272 game frames a second with the framework off at 1080). These runs present at the display's 240 a second and spend about 3.5 ms a frame in `present.total`, most of it waiting for the GPU, so the panel's work mostly overlaps that wait. Its own cost is about 0.13 ms a frame: `frame.ui` holds the document's update and RmlUi's update, `draw.ui` gains the copy and comparison of the radar, power bar and cameo grid from the sidebar surface (about 0.03 ms), and `present.ui` is RmlUi's render of the document. The document recomputes its places and colours only when the panel moves, changes size or shows another tab; each frame it reads only the button and tab states and the readouts. A first version that rebuilt every box each frame spent 0.11 ms in `frame.ui`.

### Classic sidebar document

With the classic sidebar shown by its document (`tests/autotest/classic-sidebar-perf.txt`: the build panel script in the classic interface style, run to frame 6000), uncapped, three alternating runs of each setting, with one other game running on the machine. Medians of the game frames a second in the Perf lines and of the phase averages:

| Size | `HudFramework` | Game frames/s | `frame.ui` ms | `draw.ui` ms | `present.ui` ms |
|---|---|---|---|---|---|
| 1080 | no / yes | 248 / 247 | 0 / 0.02 | 0.02 / 0.09 | 0 / 0.01 |
| 2160 | no / yes | 320 / 322 | 0 / 0.02 | 0.02 / 0.10 | 0 / 0.02 |

The rates are inside the run-to-run spread (245 to 278 at 1080, 298 to 370 at 2160). `draw.ui` gains the comparison of the sidebar surface with what was sent last and the widening of the bands that changed; the classic path stops copying the sidebar to the screen, so `draw.hud` falls by about 0.02 ms. A first version sent the whole column as one picture, widening each pixel by a function call: `draw.ui` was 0.47 ms at 1080 and 0.64 ms at 2160 and `present.ui` 0.3 to 0.4 ms. Eight bands sent only when they change, widened through a table, brought both down to the figures above.

### Cost of a changing picture

The build panel's radar, power bar and cameo grid, and the classic sidebar's eight bands, are pictures the game draws and the document shows ([INGAME_UI.md](INGAME_UI.md#what-a-changed-picture-costs)). With production running, a cameo's countdown shading changes every game frame, so these pictures are the worst case for the document's cost. A first version compared each part with the surface, copied and widened the whole part when any pixel differed, and made a new texture and new geometry for it: in the classic sidebar at 3840x2160 about 74 KB went through the copy and the widening in each game frame (a changed band is 168 by 135 pixels in the 1080-row surface), and the games ran 12 percent slower than with `HudFramework=no`.

The comparison now goes row by row against the copy of the last picture and stops at nothing that did not change: only the rows from the first to the last changed one are copied, widened and sent, into the texture the element already holds. The element keeps its geometry, so RmlUi lays out and compiles nothing for a changed picture. A frame in which the game did not lock the sidebar surface reads nothing, but production keeps the surface drawn on nearly every frame (the check skipped about one frame in ten in the countdown script), so the gain there is small.

Three alternating runs of each setting at each size, uncapped, with another agent's game on the machine (one to three other `Game.exe`, so the third run of each triple at 2160 ran slow for all three settings); medians of the Perf lines. `tests/autotest/classic-sidebar-perf.txt` (Classic) and `tests/autotest/hud-panel-perf.txt` (Modern); `HudFramework` no, then the first version, then the rows version:

| Style, size | Game frames/s | `frame.ui` ms | `draw.ui` ms | `present.ui` ms | UI upload per game frame |
|---|---|---|---|---|---|
| Classic 2160 | 337 / 295 / 321 | 0 / 0.02 / 0.02 | 0.02 / 0.10 / 0.07 | 0 / 0.02 / 0.00 | n/a / n/a / 8.4 KB |
| Classic 1080 | 244.5 / 246 / 244 | 0 / 0.02 / 0.02 | 0.02 / 0.08 / 0.06 | 0 / 0.01 / 0.00 | n/a / n/a / 8.0 KB |
| Modern 2160 | 248.5 / 246 / 245 | 0 / 0.08 / 0.08 | 0.09 / 0.11 / 0.03 | 0 / 0.03 / 0.03 | n/a / n/a / 6.5 KB |
| Modern 1080 | 243 / 242 / 241 | 0 / 0.08 / 0.08 | 0.07 / 0.10 / 0.03 | 0 / 0.03 / 0.03 | n/a / n/a / 5.6 KB |

Classic at 2160 is the only case that runs above the display's 240 presents a second, so it shows the cost directly: the loss against `HudFramework=no` fell from 12.5 to 4.7 percent (0.42 to 0.15 ms a game frame), `present.ui` fell to zero and `draw.ui` by 0.03 ms. The other three sit at the display rate, where a game frame rate cannot show 0.1 ms. Their phase times show it instead: the Modern `draw.ui` fell by 0.07 ms. The 5 percent that remains in the Classic 2160 case is the comparison of 8 bands every frame (about 0.04 ms), `frame.ui`, the overlay's own GPU work (`present.gputime` rises by about 0.1 ms), and the slower game phases beside them (`draw.tilecopy`, `draw.objects` and `frame.logic` each rise by 0.01 to 0.02 ms, probably from the cache the comparison reads through). A smaller comparison would need the game to report the rectangles it redraws, or the surface to list its written pages as the map surfaces do.
### Classic command strip document

The classic command strip is drawn on a surface of its own, and only when it changed, and its document shows that surface ([INGAME_UI.md](INGAME_UI.md#the-classic-command-strip)). Before, the old code drew the strip and redrew its buttons into the frame on every frame the HUD redrew, and production on the sidebar makes that every frame. Both builds below have `HudFramework=yes` and the classic interface style, and the sidebar is a document in both, so the difference is the strip alone. `tests/autotest/classic-sidebar-perf.txt` (production) and `tests/autotest/classic-strip-perf.txt` (nothing changing), uncapped, medians of three runs, one build after the other:

| Script, size | Build | Game frames/s | `frame.ui` ms | `draw.hud` ms | `draw.ui` ms | `present.ui` ms | UI upload per second |
|---|---|---|---|---|---|---|---|
| Production, 1080 | before / after | 248 / 250 | 0.02 / 0.02 | 0.194 / 0.042 | 0.055 / 0.025 | 0.00 / 0.00 | 1.66 MB / 1.69 MB |
| Production, 2160 | before / after | 281 / 733 | 0.02 / 0.02 | 0.185 / 0.042 | 0.053 / 0.025 | 0.00 / 0.00 | 1.83 MB / 1.77 MB |
| Idle, 1080 | before / after | 242 / 237 | 0.00 / 0.00 | 0.001 / 0.001 | 0.076 / 0.075 | 0.00 / 0.00 | none / none |
| Idle, 2160 | before / after | 242 / 241 | 0.05 / 0.05 | 0.001 / 0.001 | 0.077 / 0.076 | 0.02 / 0.02 | none / none |

With production running the strip costs 0.14 ms less in `draw.hud` (the backdrop) and 0.03 ms less in `draw.ui` (the buttons, drawn by the gadget list) a game frame, and the document sends nothing for it: the upload counters are those of the sidebar alone. With nothing changing, neither build redraws the strip and the phases are the same. At 2160 the first version of the strip document lowered the game frame rate from 281 to 247 (medians of six alternating runs): the cheaper frames let presents outrun the display, and each present then waited for it ([Presents faster than the display](#presents-faster-than-the-display)). With presents paced on the nanosecond clock the same script runs at 733, and `draw.hud` after the first five seconds reads 0.03 to 0.05 ms against 0.17 to 0.18 ms before the strip document. At 1080 the display's 240 presents a second hides the saving in the frame rate.

### Classic credits document

The classic credits readout is drawn on a surface of its own, and only when the count moves or a mission timer runs, and its document shows that surface ([INGAME_UI.md](INGAME_UI.md#the-classic-credits)). Before, the readout was the top 16 rows of the sidebar surface, so every change of the count made the sidebar's first band compare its rows and the document send the changed ones. Both builds below have `HudFramework=yes` and the classic interface style, and the sidebar is a document in both. At 1920x1080, uncapped, medians of three alternating runs, one build after the other (`classic-credits-perf`: the count rises and falls on nearly every game frame; `classic-sidebar-perf`: production, where each purchase moves the count; `classic-credits-idle-perf`: nothing changes):

| Script | Build | Game frames/s | `frame.ui` ms | `draw.hud` ms | `draw.ui` ms | `present.ui` ms | UI upload per second |
|---|---|---|---|---|---|---|---|
| Count changing | before / after | 1441 / 1472 | 0.01 / 0.02 | 0.02 / 0.02 | 0.03 / 0.01 | 0.00 / 0.00 | 5.6 MB / 5.8 MB |
| Production | before / after | 995 / 998 | 0.02 / 0.025 | 0.21 / 0.215 | 0.04 / 0.03 | 0.00 / 0.00 | 9.1 MB / 6.3 MB |
| Idle | before / after | 1578 / 1550 | 0.01 / 0.02 | 0.01 / 0.01 | 0.01 / 0.01 | 0.00 / 0.00 | none / none |

While the count changes, the document sends the readout's changed rows, the same bytes a game frame (3.9 KB) as the sidebar's first band did, and `draw.ui` falls by 0.02 ms because the sidebar's bands are compared without the readout's rows. With production the upload falls by a third: a band sends the rows from its first to its last changed row, so a change of the count and one lower in the same band (the radar) sent everything between them, and now each sends its own rows. The rates are inside the run-to-run spread. While nothing changes the document sends nothing, as before; the one extra document costs about 0.01 ms a frame in RmlUi's update pass (`frame.ui` reads 0.01 before and 0.02 after, and the idle frame rate is 1.8 percent lower, with other games running on the machine). The document places itself again only when its box or the frame's scale changed.

### Radar at screen resolution

With the build panel document up, the radar is drawn at the size of its box in window pixels ([INGAME_UI.md](INGAME_UI.md#the-radar-at-screen-resolution)), 447 by 210 at 3840x2160 against the 238 by 112 sidebar part that was stretched before. `tests/autotest/bench-minimap-perf.txt` plays Bay of Pigs (127 by 129 cells shown, the largest stock map we have) revealed, with 24 tanks driving across it and the view panned every 20 game frames, uncapped at 3840x2160 with `HudFramework=yes`. Three runs of the build before the change and three after, with other games running on the machine; medians over each run's seconds:

| Build | Game frames/s | `draw.hud` ms | `draw.ui` ms | `frame.ui` ms | `present.ui` ms | `ui upload bytes` a draw |
|---|---|---|---|---|---|---|
| before | 1239 / 1417 / 1377 | 0.00 | 0.01 | 0.06 to 0.07 | 0.03 | about 2,000 |
| after | 1470 / 1465 / 1475 | 0.00 to 0.01 | 0.02 | 0.05 | 0.03 | about 9,600 |

The frame rate moved within the spread of the runs. The radar's own drawing (`draw.hud`, which holds the sidebar and the radar) stays under 0.01 ms a draw: the radar still redraws only the pixels of the cells, blips and outlines that changed, and on this map a picture with 3.5 times the pixels costs no more than the rounding of the Perf lines shows. `draw.ui` rises by about 0.01 ms: the picture is compared and sent from the radar's own surface, only when the game drew on it, and only its changed rows. The upload grows about fivefold, to about 9.6 KB a draw (about five rows of 447 pixels), because the rows between a moving blip and the view outline are now 1.9 times as long and there are 1.9 times as many of them. A change of size builds the picture again once, which redraws every pixel (`Complete_Radar_Refresh`).

## Game logic on a large Mental Omega mission

On the Mental Omega Epsilon mission ETOTAL, played without input to frame 6,000 at 1280x720 with `GpuRender=yes`, `GpuVoxels=no`, the frame limit off and the Perf lines on, a game frame's logic took 5.0 to 5.7 ms on average, with about 2,800 objects running their AI each frame (first pass, 2026-11-14). `threat` took 32% of it (31 target scans a frame walked about 21,000 ring cells), `building` 33% (base defences' target scans, and the count of soldiers overpowering a structure, about 12% of all logic), `infantry` and `unit` 23% and 20% with no single function above 2%, `detach` 16% (39 removals a frame, mostly particles and bullets, each a walk over about 3,000 holders) and `other` (particle systems, bullets and animations) 15%.

Frames whose logic took over 30 ms were mostly not slow work. A per-frame check of the thread's processor time against the clock showed the game thread not running for most of such a frame while other programs used the machine. The frames that did that much work were one-offs: the mission start (reshrouding and revealing the map, 21 and 26 ms, and removing 4,975 overlay objects, 23 ms), a trigger that gives a group of units to another house (11 ms, and 535 target scans in that frame, 17 ms), and a time-freezing super weapon at about frame 1,010 whose blast reached several hundred objects (38 to 52 ms).

Four changes leave the game state the same:

- Ring scans. A ring cell with no occupier is no longer passed to `Evaluate_Cell`, which finds nothing there, and `Evaluate_Just_Cell` is called only for a computer house at a difficulty that destroys walls, the only case where it returns a value.
- Overpowering soldiers. `BuildingClass::Overpowerer_Count` walks `Infantry` instead of `Technos`. Only soldiers overpower, and the two lists hold the same soldiers whenever the count is taken.
- Removal broadcast. The kind of each holder is kept beside `ObjectPtrTracker` ([Object removal broadcast](#object-removal-broadcast)). While recording, the visit count used to take a second walk over every holder, which the `detach` phase and the overlay's logic time included; the walk now counts its own visits.
- Slow frame counts. The `logic over 20 ms`, `logic over 33 ms` and `logic over 50 ms` counters ([Perf lines](#perf-lines)).

Each change gave the same `hash` lines (every 30 frames) as the build before it on ETOTAL and EMIGDAL to frame 6,000 and on the `camera-determinism-still.txt` skirmish. During development the ring scan ran the old walk beside the new one, with the random-number state put back between them: 186,000 scans gave the same target, value and result. `OPENYR_DETACH_CHECK=1` over ETOTAL checked 230 million skipped visits with no difference.

Over two batches of three alternating pairs of ETOTAL runs (two to four other games running), the logic average fell from 5.7 to 4.0 ms (p95 10.8 to 8.4 ms): `threat` from 1.95 to 1.34 ms, `building` from 1.89 to 1.09 ms and `detach` from 0.85 to 0.37 ms. The worst frames (48 and 53 ms) are the one-off frames above and frames where the game thread did not run, so they did not change.

## Game logic on large missions, December 2026

A second pass over the game logic used ETOTAL and EMIGDAL as before, and added the heaviest Gedo Edition co-op maps (every seat filled, no input, 8,000 frames), the late-game benchmark with seven computer houses and the large battle. All runs were at 1280x720 with `GpuRender=yes`, `GpuVoxels=no`, the frame limit off, the Perf lines on and the autotest detail log off (`detaillog 0`); with the detail log on, formatting and writing its lines took about 5% of logic on ETOTAL.

Each change leaves the game state the same:

- Cell occupancy filter. A ring scan read every cell of its square to find the few with an occupier, and each read missed the cache: 10% of all logic on ETOTAL. `CellOccupancyBits` (`map.h`) holds one bit per cell location. A clear bit means the map has a cell there with no occupier on the ground or on a bridge, and the scan skips it without reading the cell. `CellClass::Occupy_Down` sets the bit, the scan clears the bit of a cell it read and found empty, and a location without a cell keeps its bit set, so the scan still reads it as before. `Refresh_Cell_Occupancy` rebuilds the bits after `Invalidate_Cell_Occupancy`, which every change to the slots of `Map.Array` calls: allocating, freeing and re-initialising the cells, resizing the map, and loading a game. `MapClass::In_Radar` is inline now.
- Removal broadcast. The rules in [Object removal broadcast](#object-removal-broadcast): no animation is visited for an object no animation stored, no particle is visited at all, a particle visits only its own system, a bullet visits units and structures only when an interceptor could have targeted it, and bullet and particle removals walk the short holder list.
- Base centre. `HouseClass::Recalc_Center` asked for the price of every structure, and each price read every structure of the house for its factory plant bonus. The price is now worked out once per structure type in a pass. On Gedo coop_paradoxPVP (about 1,700 structures) this was 3.6% of logic.
- Flags for rare states. `HouseClass::Is_Being_Drained` walked every structure for each power plant each frame, `HouseClass::Battery_Affects` walked the house's super weapons for each structure each frame, and `AircraftClass::Airstrike_Caller` walked every object for each aircraft. `TechnoClass::DrainsExist`, `SuperClass::ChargeDrainsExist` and `TechnoClass::AirstrikesExist` are false until the first drain, the first switched-on charge-drain super weapon and the first airstrike plane of the scenario; while one is false its walk is skipped. A load sets all three, and `Clear_Scenario` resets them after it has deleted every object and house.
- Piggyback lookup. `Piggyback_Of` calls the locomotor's `IPiggyback::As_Piggyback` (`ipiggy.h`) instead of a `dynamic_cast` across the class hierarchy, which every unit and soldier made each frame.
- Timing. `LogicClass::AI` reads the clock once per object instead of twice: an object's time runs from the end of the object before it. With recording on, the clock reads were about 10% of the recorded logic time; this removes about a quarter of them.

How it was checked. The `hash` lines (one every 30 frames) of the builds before and after were the same on ETOTAL and EMIGDAL to frame 6,000, on Gedo coop_awither and DYZ to frame 8,000, on the late-game benchmark, the large battle and the `camera-determinism-still.txt` skirmish. `OPENYR_OCCUPANCY_CHECK=1` reads every cell a scan skips and logs `CELL OCCUPANCY CHECK DIFFERENCE` for one that is missing or occupied; `OPENYR_DETACH_CHECK=1` is described in [Object removal broadcast](#object-removal-broadcast). Both switches were on for ETOTAL (110 million skipped cells, 280 million skipped visits), EMIGDAL (215 million and 1,065 million), and coop_awither and DYZ to frame 1,500, with no difference logged. `tests/autotest/removal-and-scan-skips.txt` is a small battle to run with both switches.

Two runs of the build before of one scene do not always give the same hashes, which limits what a comparison can show there. Gedo coop_paradoxPVP differs between two such runs from frame 330 every time, so it was used for timing only. One of three runs of the build before of EMIGDAL differed from the other two from frame 810; the three runs after matched the other two.

Logic time in ms a game frame, the build before the changes and the build after run in turn with no other game running (2026-12-04):

| Scene | Frames | Runs each | Before | After | Change | What fell most |
|---|---:|---:|---:|---:|---:|---|
| ETOTAL | 6,000 | 3 | 3.10 | 2.48 | -20% | `building` 0.86 to 0.63, `ring` 0.73 to 0.54, `detach` 0.33 to 0.18 |
| EMIGDAL | 6,000 | 2 of 3 | 3.94 | 2.88 | -27% | `building` 1.59 to 1.01, `ring` 1.01 to 0.64, `detach` 0.61 to 0.29 |
| Gedo coop_awither | 8,000 | 1 | 5.02 | 3.39 | -32% | `building` 2.72 to 1.75, `ring` 1.81 to 1.08 |
| Gedo DYZ | 8,000 | 1 | 5.82 | 4.00 | -31% | `building` 3.04 to 2.01, `ring` 1.77 to 1.28 |
| Gedo coop_paradoxPVP | 8,000 | 1 | 14.64 | 11.69 | -20% | `detach` 4.81 to 1.70; frames over 20 ms 1,167 to 370 |
| Late-game benchmark | 10,800 | 1 | 4.83 | 4.52 | -6% | `detach` 0.13 to 0.07; `pathfind` is 2.2 of it and did not change |
| Large battle | 7,200 | 1 | 0.25 | 0.24 | | |

On ETOTAL the median of the per-second p95 values fell from 4.4 to 3.6 ms. Its worst frame (51 to 58 ms) and its frames over 20 ms (7 a run) are the one-off frames listed under [Game logic on a large Mental Omega mission](#game-logic-on-a-large-mental-omega-mission) and did not change. The first EMIGDAL pair is left out: other load during its run before gave 6.06 ms against 3.21 ms.

Structures spend their time as follows, measured after the changes with temporary counters (frames 1 to 6,000). Target scans are about a third of `building` (31% on ETOTAL, 32% on DYZ); before the changes the ring walk was larger, so their share was higher. The rest is work every structure does each frame, so the number of structures matters as much as the range of the defences. On ETOTAL armed structures (209 a frame) take 57% of `building` at 1.83 microseconds each, factories (39) 8%, power plants (77) 6% and the rest (297) 29%; on DYZ armed structures (821) take 53% at 1.25 microseconds each and factories (81) 13% at 3.06. The ring walk that is left, without the evaluation of the candidates it finds, is 0.12 ms a frame on ETOTAL and 0.40 ms on DYZ.

Still open on 2026-12-04, as shares of logic: on ETOTAL the clock reads of recording (roughly 8%), the ring walk (4%), `Update_Radar_Position` and the shroud lookups under it (3%), and `BuildingClass::Overpowerer_Count` (1%; 4% on coop_awither, a pass over every soldier for each structure that is off or short of power). On coop_paradoxPVP: path searches (2.3 ms a frame) and the sorted insert into the map layers for each new animation (2.5%). The removal broadcasts of cloaking units and soldiers (about 60,000 in 8,000 frames) went to the referrer lists on 2026-12-06 ([Referrer lists](#referrer-lists)).

## A set of scenes at a 4K map view, December 2026

On 2026-12-13 we timed nine scenes under the conditions of the headline: 3840x2160 map view at the furthest zoom a
player can reach (`ZoomOutView=4K`), no input, hidden window, no frame limit, one draw for each game frame, default
settings (`GpuRender=yes`, `GpuVoxels=no`) unless the row says otherwise. Each mission is timed over frames 1,400 to
4,000, the c_battlecity skirmish (five computer players) over frames 5,000 to 9,000 and the octagonymega skirmish
(seven computer players) over frames 9,000 to 13,000. Three to six other games and compilers ran on the PC during
these runs, so the times are higher than the ones in [PERF_REWORKS.md](PERF_REWORKS.md) and two runs of one build
differ by up to 15%. The build before and the build after ran in turn, twice each; the table gives the mean of the
two. Times are ms a game frame. Present is part of the draw, and the upload is part of the present. The worst 1% is
the median of the 99th percentiles that `perfoverlay report` logs for each five seconds.

| Scene | Build | Frames a second | Frame | Logic | Draw | Present | Upload | Worst 1% |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Mental Omega Epsilon 22 "Unthinkable" (ETOTAL), the headline | before | 152 | 6.63 | 3.13 | 3.10 | 1.12 | 0.54 | 12.2 |
| | after | 162 | 6.23 | 3.16 | 2.66 | 0.66 | 0.40 | 11.3 |
| The same, `GpuVoxels=yes` | before | 151 | 6.62 | 3.15 | 3.06 | 1.11 | 0.64 | 13.3 |
| | after | 166 | 6.11 | 2.89 | 2.84 | 1.02 | 0.58 | 12.1 |
| Mental Omega skirmish c_battlecity, five computer players | before | 493 | 2.05 | 0.62 | 1.30 | 0.52 | 0.25 | 4.1 |
| | after | 531 | 1.89 | 0.60 | 1.16 | 0.41 | 0.22 | 3.8 |
| Mental Omega Special Ops "Time Capsule" (FCAPSULE), large and dark | before | 150 | 6.74 | 4.55 | 1.60 | 0.57 | 0.28 | 45.5 |
| | after | 162 | 6.17 | 4.07 | 1.51 | 0.46 | 0.26 | 14.4 |
| Mental Omega FBEYOND, the mission with the most ships | before | 338 | 2.97 | 1.43 | 1.36 | 0.50 | 0.25 | 4.9 |
| | after | 364 | 2.75 | 1.36 | 1.21 | 0.40 | 0.23 | 5.1 |
| Mental Omega ENIGHT, a night mission | before | 281 | 3.59 | 1.63 | 1.64 | 0.60 | 0.31 | 6.3 |
| | after | 293 | 3.41 | 1.64 | 1.45 | 0.40 | 0.26 | 5.9 |
| Mental Omega skirmish octagonymega, seven computer players | before | 464 | 2.16 | 1.13 | 0.79 | 0.28 | 0.17 | 4.1 |
| | after | 466 | 2.17 | 1.12 | 0.80 | 0.29 | 0.17 | 4.4 |
| Stock Allied mission 7 (ALL07SMD) | before | 982 | 1.03 | 0.26 | 0.70 | 0.30 | 0.17 | 1.8 |
| | after | 1,050 | 0.96 | 0.24 | 0.65 | 0.28 | 0.16 | 1.7 |
| Stock Soviet mission 7 (SOV07TMD) | before | 795 | 1.27 | 0.49 | 0.67 | 0.28 | 0.16 | 2.3 |
| | after | 791 | 1.26 | 0.49 | 0.67 | 0.28 | 0.16 | 2.1 |

The `GpuVoxels=yes` row, octagonymega and the two stock missions are not touched by the two changes below; their
differences are the spread between runs. No run logged a GPU pass fallback, and no pass was refused because its
voxel layers did not fit the model store.

The `hash` lines (one every 30 frames) of the four runs of each scene are the same.

### Draw calls of a pass without GPU voxels

A pass without GPU voxel parts drew its blits in recorded order, so each object's shadow and body ended a run of
quads: 1,043 quad draw calls a pass on ETOTAL against 72 with `GpuVoxels=yes`. About 60% of the present was the
submission of those draw calls. Every pass now gathers its blits by program and state (`GpuBlitGrouping`,
[GPU_MAP.md](GPU_MAP.md)), which leaves about 61 quad draw calls a pass on ETOTAL. The present fell from 1.12 to 0.66
ms there, and by 0.10 to 0.20 ms on c_battlecity, FCAPSULE, FBEYOND and ENIGHT. The order itself costs about 0.08 ms a
pass on ETOTAL (`Gpu_Blit_Order`, 11% of the present that is left).

The `gpucheck` step on ETOTAL (27 passes at frames 1,500, 2,500 and 3,500 onward) gives at most 2 steps of difference
from the software picture in every pass with the blits gathered. Window pictures at frames 1,501, 1,504, 2,501 and
3,513 are the same with `GpuBlitGrouping=yes` and `no`. `tests/autotest/gpu-blit-grouping.txt` counts the quad draw
calls of a pass of tanks and riflemen: 29 with the key on, 102 with it off.

With `GpuBlitGrouping=no` the `gpucheck` step reports 4 of the 27 passes far from the software picture (up to 64,600
pixels, 63 steps) while the window pictures of those frames match. We have not found the cause; it is in what the
check replays in recorded order.

### Blasts with a very large cell spread

FCAPSULE has warheads with `CellSpread=225`. Each blast of one built the list of the cells beyond the spread table
again, about 165,000 cells sorted by distance, which took 42 to 55 ms about twice a second.
`CellSpread::Cells_Beyond_Table` now keeps the list of each radius, and `Collect_Cell_Hits` reads it in place. The
worst 1% of frames on FCAPSULE fell from 45.5 to 14.4 ms. The slow frames that are left spend their time in the loop
of `Collect_Cell_Hits` over those cells.

### The headline frame after the first changes

Samples of the main thread on ETOTAL with `GpuVoxels=no` before the two changes put 47% of a frame in the logic, 30%
in the draw without the present, 17% in the present and 6% between the timed parts. Open on 2026-12-13:

- Software voxel bodies drawn without the cache, about 0.3 ms a draw: the Mental Omega plane types with
  `DisableVoxelCache=yes` are rendered afresh on every draw.
- Target scans, 28% of the logic.
- The chopped products and sums of `Gamemd_Length_2D` and `Gamemd_Length_3D` call the C library's `fma`, about 5% of
  the logic on ETOTAL and 7% on FCAPSULE. A whole-number path gave the same hashes but no gain we could measure
  under the load of that day, so it is not in the build.
- Between the timed parts: `RenderScene_Fill`, `LayerClass::Sort` (about 0.09 ms) and the deferred deletions.

The first three were taken up later that day
([Voxel pictures, target scans and large blasts](#voxel-pictures-target-scans-and-large-blasts-december-2026)).


## Voxel pictures, target scans and large blasts, December 2026

Later on 2026-12-13 we timed the nine scenes of [the set above](#a-set-of-scenes-at-a-4k-map-view-december-2026)
again, under the same conditions and with the same method, for the changes of this section. Two to five other games
and compilers ran on the PC during the runs. The build before, a build with only the new clock of the timed phases,
and the build after ran in turn, twice each. The table gives the mean of the two runs.

| Scene | Build | Frames a second | Frame | Logic | Draw | Present | Upload | Worst 1% |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Mental Omega Epsilon 22 "Unthinkable" (ETOTAL), the headline | before | 169 | 5.91 | 2.99 | 2.52 | 0.63 | 0.38 | 11.2 |
| | after | 199 | 5.03 | 2.45 | 2.17 | 0.61 | 0.37 | 9.9 |
| The same, `GpuVoxels=yes` | before | 156 | 6.43 | 3.10 | 2.92 | 1.05 | 0.61 | 12.4 |
| | after | 187 | 5.40 | 2.33 | 2.69 | 0.96 | 0.55 | 9.8 |
| Mental Omega skirmish c_battlecity, five computer players | before | 542 | 1.84 | 0.58 | 1.14 | 0.40 | 0.22 | 3.4 |
| | after | 546 | 1.83 | 0.53 | 1.18 | 0.41 | 0.22 | 3.6 |
| Mental Omega Special Ops "Time Capsule" (FCAPSULE), large and dark | before | 172 | 5.84 | 3.82 | 1.43 | 0.41 | 0.25 | 13.8 |
| | after | 199 | 5.02 | 3.10 | 1.34 | 0.38 | 0.23 | 12.3 |
| Mental Omega FBEYOND, the mission with the most ships | before | 360 | 2.78 | 1.39 | 1.21 | 0.39 | 0.22 | 4.8 |
| | after | 365 | 2.74 | 1.28 | 1.27 | 0.40 | 0.23 | 4.4 |
| Mental Omega ENIGHT, a night mission | before | 290 | 3.46 | 1.67 | 1.45 | 0.40 | 0.25 | 6.4 |
| | after | 325 | 3.12 | 1.42 | 1.39 | 0.38 | 0.24 | 5.4 |
| Mental Omega skirmish octagonymega, seven computer players | before | 537 | 1.86 | 0.96 | 0.68 | 0.24 | 0.14 | 3.3 |
| | after | 544 | 1.84 | 0.87 | 0.73 | 0.26 | 0.15 | 3.7 |
| Stock Allied mission 7 (ALL07SMD) | before | 1,129 | 0.89 | 0.22 | 0.60 | 0.25 | 0.15 | 1.5 |
| | after | 1,161 | 0.87 | 0.19 | 0.61 | 0.25 | 0.15 | 1.5 |
| Stock Soviet mission 7 (SOV07TMD) | before | 827 | 1.21 | 0.47 | 0.63 | 0.25 | 0.15 | 2.0 |
| | after | 881 | 1.14 | 0.40 | 0.63 | 0.25 | 0.15 | 2.0 |

Part of the fall in the logic column is the clock and not the game. The timed phases now read the processor's time
stamp counter ([Limits](#limits)), which costs less than the performance counter, and a ring scan times each
occupant it evaluates. That lowers the times a recording shows; with recording off the game reads no clock
there and gains nothing. The next table separates the two for the logic and for `frame.threat`, in ms a game frame.

| Scene | Logic before | Clock only | After | `frame.threat` before | Clock only | After |
|---|---:|---:|---:|---:|---:|---:|
| ETOTAL | 2.99 | 2.87 | 2.45 | 0.85 | 0.77 | 0.51 |
| ETOTAL, `GpuVoxels=yes` | 3.10 | 2.86 | 2.33 | 0.87 | 0.76 | 0.49 |
| c_battlecity | 0.58 | 0.56 | 0.53 | 0.07 | 0.06 | 0.05 |
| FCAPSULE | 3.82 | 3.34 | 3.10 | 0.99 | 0.86 | 0.56 |
| FBEYOND | 1.39 | 1.28 | 1.28 | 0.34 | 0.28 | 0.20 |
| ENIGHT | 1.67 | 1.45 | 1.42 | 0.28 | 0.25 | 0.18 |
| octagonymega | 0.96 | 0.92 | 0.87 | 0.03 | 0.03 | 0.02 |
| ALL07SMD | 0.22 | 0.20 | 0.19 | 0.02 | 0.02 | 0.01 |
| SOV07TMD | 0.47 | 0.44 | 0.40 | 0.03 | 0.02 | 0.01 |

Two runs of one build differ by up to 16% under this load, which is more than the clock-only step on most scenes;
the two runs of FCAPSULE gave 3.53 and 4.10 ms of logic before and 3.00 and 3.20 ms after.

The `hash` lines (one every 30 frames) of the six runs of each scene are the same. No run logged a GPU pass fallback.
Window pictures of ETOTAL and FCAPSULE at frames 400, 900, 1,500, 2,500 and 3,500 are the same file, byte for byte,
from the build before and the build after.

### Kept pictures of uncached voxel types

gamemd renders the body of a type with `DisableVoxelCache=yes` on every draw: `TechnoClass::Draw_Voxel` (0x706640)
uses no cache entry for it. The Mental Omega plane types have the key, and ETOTAL rendered four such bodies a draw,
about 0.3 ms.

The software path now keeps the picture of such a body, found by every input of its rendering: the voxel and
animation files, the frame, the matrix, the light direction, `VoxelSpecularStrength`, `VoxelShadeScale` and
`VoxelSpecularFromView`. The same inputs give the same picture, so what is drawn does not change. The first draw with
a set of inputs only notes it; the second stores the picture, so a body that turns or banks through a pose once
leaves nothing behind. A draw that uses a stored picture counts in `voxel hit`.

The pictures are not kept, and the body is rendered as before, in these cases:

- `GpuVoxels=yes`, where the GPU draws the body.
- A sinking body, which the render path clips.

The pictures live in a store of their own, 32 MB, and are discarded when the voxel cache is. At 4,096 noted sets of inputs the sets
without a picture are forgotten; when that is not enough, or the store is full, all are.

On ETOTAL `voxel uncached` fell from 4.0 a draw to none and `draw.voxels` from 0.38 to 0.04 ms a draw.

`OPENYR_EXACT_VOXEL_CHECK=1`, or the `exactvoxelcheck` autotest step, renders the body again at every use of a kept
picture and logs `EXACT VOXEL CHECK DIFFERENCE` when the two differ. ETOTAL and FCAPSULE to frame 4,000 logged none.
`tests/autotest/voxel-exact-picture.txt` runs six Harriers with the key set under the check.

In December 2026 the same was done for every body without a cache key and for the parts of a composed vehicle
([Large missions, second round](#large-missions-second-round-december-2026)).

### Target scan rings

A ring scan visited every cell of each ring and asked the occupancy filter about it, one cell at a time: 92 million
cells on ETOTAL to frame 4,000. `TechnoClass::Scan_Threats_Ring` now takes the cells of a
ring that may be occupied straight from the filter, a word of 32 cells at a time (`Next_Cell_May_Be_Occupied`,
`map.h`). A ring is two rows and two columns, so the filter has a second bitmap with the bits of a column side by
side (`CellOccupancyColumnBits`). The cells are visited in the order of the old walk: along the two rows, the top
row's cell before the bottom row's at each place, then the same for the two columns. `MapClass::Radar_Span` gives the
part of a row or column inside the radar area, so the `ring cells` count is unchanged.

The scan keeps the cell-by-cell walk in two cases: a ring that reaches past the cell array, and a scanner that
values walls (a computer house at a wall-destroying difficulty whose first weapon damages walls on the ground). No
scanner on ETOTAL or FCAPSULE valued walls.

A scan also asked for the scanner's weapon damage, to learn whether it heals, up to three times for each candidate.
It now asks once a scan.

`OPENYR_OCCUPANCY_CHECK=1` walks every ring cell by cell as before, and first compares the cells and the cell count
that the new walk gives for the ring; a difference logs `RING WALK CHECK DIFFERENCE`. ETOTAL, FCAPSULE and
c_battlecity logged none, with the same hash lines.

Still in `frame.threat`: the map-wide scans, which run the fire test and the threat value for each candidate, and
the tests of `Passes_Before_Disguise_Roll` for the occupants a ring scan finds.

### Cells a large blast can affect

A blast with `CellSpread=225` (FCAPSULE) visited about 165,000 cells past the spread table in order of distance, and
read each one. `Collect_Cell_Hits` (`combat.cpp`) now first reads the square around such a blast row by row and marks
the cells that have something for it: an occupier at the blast's level, a wall, a veinhole monster, or ore the
warhead can reduce. The walk in order of distance then skips an unmarked cell without reading it. A blast inside the
spread table is not changed.

`OPENYR_SPREAD_CHECK=1` reads every skipped cell and logs `CELL SPREAD CHECK DIFFERENCE` for one that has something
for the blast. FCAPSULE to frame 4,000 logged none.

The slowest logic frame of each second on FCAPSULE had a median of 13.3 and 14.7 ms in the two runs before, 11.1 and
12.5 ms with the clock alone, and 9.5 and 11.1 ms after. The worst 1% moved less than the spread between runs. Such a
blast still reads every cell of its square that is on the map for its marks, up to 203,000 cells.

### Whole-number lengths

`Gamemd_Length_2D` and `Gamemd_Length_3D` (`gmmath.cpp`) made their chopped products and sums with the C library's
`fma`. When every component is below 2^25 in magnitude, the squares and their sum are whole numbers that a 64-bit
integer holds exactly, so the functions now add them as integers and chop the sum to a single once. Larger components
take the old path. `tests/gmmath` compares both functions with the old result for 400,000 vectors and the values at
the limit.

Three runs with and three without the change gave a mean logic time of 2.28 against 2.34 ms on ETOTAL and 2.86
against 3.07 ms on FCAPSULE, with the same hash lines. Both differences are inside the spread between runs.

### Open after this round

- The map-wide target scans: about 7% of the logic on ETOTAL before this round, in the fire test and threat value of
  each candidate.
- On FCAPSULE, the shroud and cloak tests and `Update_Radar_Position` of each object, about 8% of the logic.
- The marks of a blast with a very large cell spread: one read of each cell of its square.
- Between the timed parts of a frame: `RenderScene_Fill`, `LayerClass::Sort` and the deferred deletions.

## Jumpjet claims, shroud tests and blast walks, December 2026

A third round on 2026-12-13 started from samples of the main thread on ETOTAL and FCAPSULE, after the changes of
[the section above](#voxel-pictures-target-scans-and-large-blasts-december-2026). The shares below are of the logic
samples of a scene.

| What | ETOTAL | FCAPSULE |
|---|---:|---:|
| `JumpjetLocomotionClass::Relocate_If_Claimed` | 2.9% | 9.5% |
| `TechnoClass::Update_Radar_Position`, of which `MapClass::Is_Shrouded` | 4.5%, 1.9% | 8.0%, 4.9% |
| Map-wide target scans (`Scan_Threats_Full`) | 5.7% | none |
| `Collect_Cell_Hits` with the marks of a large blast | none | 4.0% |
| `FootClass::Is_Recruitable` from the production of the computer houses | 2.5% | 2.3% |
| `BuildingClass::Overpowerer_Count` | 2.0% | 1.4% |

The jumpjet test was not on the list of the round before and was the largest cost on FCAPSULE, so we took it first.

We timed the nine scenes of [the set above](#a-set-of-scenes-at-a-4k-map-view-december-2026) again under the same
conditions and with the same method. Two to eight other games and compilers ran on the PC during the runs. The
build before and the build after ran in turn, twice each. The table gives the mean of the two runs.

| Scene | Build | Frames a second | Frame | Logic | Draw | Present | Upload | Worst 1% |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Mental Omega Epsilon 22 "Unthinkable" (ETOTAL), the headline | before | 214 | 4.68 | 2.30 | 2.01 | 0.57 | 0.35 | 8.3 |
|  | after | 226 | 4.43 | 2.10 | 1.97 | 0.56 | 0.34 | 7.8 |
| The same, `GpuVoxels=yes` | before | 200 | 5.00 | 2.15 | 2.50 | 0.89 | 0.51 | 8.4 |
|  | after | 211 | 4.73 | 1.93 | 2.46 | 0.87 | 0.50 | 7.8 |
| Mental Omega skirmish c_battlecity, five computer players | before | 584 | 1.71 | 0.49 | 1.10 | 0.38 | 0.21 | 3.3 |
|  | after | 606 | 1.65 | 0.46 | 1.07 | 0.37 | 0.20 | 3.2 |
| Mental Omega Special Ops "Time Capsule" (FCAPSULE), large and dark | before | 224 | 4.47 | 2.73 | 1.23 | 0.36 | 0.21 | 10.0 |
|  | after | 245 | 4.09 | 2.33 | 1.24 | 0.36 | 0.21 | 10.7 |
| Mental Omega FBEYOND, the mission with the most ships | before | 418 | 2.39 | 1.08 | 1.14 | 0.36 | 0.21 | 4.2 |
|  | after | 451 | 2.22 | 0.91 | 1.13 | 0.37 | 0.20 | 3.9 |
| Mental Omega ENIGHT, a night mission | before | 326 | 3.08 | 1.39 | 1.37 | 0.39 | 0.25 | 5.5 |
|  | after | 345 | 2.90 | 1.29 | 1.31 | 0.38 | 0.23 | 5.4 |
| Mental Omega skirmish octagonymega, seven computer players | before | 561 | 1.79 | 0.85 | 0.72 | 0.25 | 0.15 | 3.6 |
|  | after | 572 | 1.75 | 0.83 | 0.71 | 0.25 | 0.15 | 3.3 |
| Stock Allied mission 7 (ALL07SMD) | before | 1,209 | 0.83 | 0.17 | 0.59 | 0.24 | 0.14 | 1.4 |
|  | after | 1,241 | 0.81 | 0.17 | 0.58 | 0.24 | 0.14 | 1.4 |
| Stock Soviet mission 7 (SOV07TMD) | before | 889 | 1.12 | 0.40 | 0.62 | 0.25 | 0.15 | 1.9 |
|  | after | 885 | 1.13 | 0.40 | 0.63 | 0.25 | 0.15 | 2.0 |

A first round is not in the table: compilers of other work started during several of its runs, and ETOTAL after
gave 4.82 ms of logic in it against 2.04 and 2.16 ms in the two rounds used. One pair of FBEYOND runs was repeated
for the same reason. In the rounds used, two runs of one build differ by up to 15% in logic time (ENIGHT before:
1.29 and 1.50 ms), so the rows of c_battlecity, ENIGHT, octagonymega and the two stock missions show no change we
can claim. On FCAPSULE the two runs gave 2.60 and 2.86 ms of logic before and 2.22 and 2.44 ms after. The time of
its units fell from 0.83 to 0.57 ms a frame, which is the jumpjet test, and the time of its houses from 0.15 to
0.09 ms, which is the count of recruitable objects.

The `hash` lines (one every 30 frames) of the four runs of each scene are the same. No run logged a GPU pass
fallback. The timed build lacks the last change of this section, the added invalidations in `Set_Map_Dimensions`.
With that change in, window pictures of ETOTAL and FCAPSULE at frames 400, 900, 1,500, 2,500 and 3,500 are the same
file, byte for byte, as from the build before, and one run of each scene with all four check switches of this
section set gave the same hash lines again and logged no difference.

### Cells held by a jumpjet

A jumpjet that reaches a cell another jumpjet holds moves on to a neighbour
(`JumpjetLocomotionClass::Relocate_If_Claimed`). A hovering jumpjet at its destination asks on every frame, and the
test (`Cell_Claimed_By_Other`) walked every object of the game and looked up the type of its locomotor. FCAPSULE
draws about 4,100 objects and has a few such jumpjets.

`JumpjetLocomotionClass::All_Jumpjets` now lists every jumpjet locomotor that exists, and the test asks those. A
locomotor counts when its object still moves by it. The answer is one yes or no, so the order of the list does not
matter.

`OPENYR_JUMPJET_CHECK=1` also walks every object as before and logs `JUMPJET CLAIM CHECK DIFFERENCE` when the two
answers differ.

### The local player's shroud

`Update_Radar_Position` asks `Map.Is_Shrouded` for every object the local player has not discovered, on every
frame, and `Is_Radar_Visible` asks again for every object of another house. Each answer read one or two cells. On a
dark map most objects are undiscovered: FCAPSULE spent 4.9% of its logic there.

The map now keeps a shroud filter beside the cells (`CellMappedBits` and `CellShroudedBits`, `map.h`): one bit for
each cell the local player has mapped and one for each cell the player has not. `Is_Shrouded` answers the local
player from the bits and reads a cell only when neither bit is set, which is the case for a location with no cell.
Such a location is still looked up as before, so the scratch cell for locations off the map moves as it did.

The four places that change the `IsMapped` of one cell call `Note_Cell_Mapping`. `Shroud_The_Map`, which changes
every cell, calls `Invalidate_Shroud_Filter`; a load invalidates the filter, and so does everything that
invalidates the occupancy filter.
The filter is made again when it is next asked, and when the local player is another house than it was made for.
`Set_Map_Dimensions` now invalidates both filters after each step that makes or moves cells, not only at its start.

`OPENYR_SHROUD_CHECK=1` reads the cells behind every answer and logs `SHROUD FILTER CHECK DIFFERENCE`.

`Is_Shrouded` fell from 4.9% to 2.7% of the logic samples on FCAPSULE and from 1.9% to 0.1% on ETOTAL. What is left
of `Update_Radar_Position` (6% on FCAPSULE, 4% on ETOTAL) is `Is_Radar_Visible`: the local radar test, which reads
the height of the object's cell, and the height of the object above the ground.

### The walk of a large blast

A blast with `CellSpread=225` still walked the 165,000 cells past the spread table in order of distance and asked
its marks about each one. That walk was a larger part of a blast than the marks themselves.

The marked cells are few. `BlastCellMarks::Marked_Beyond_Table` now takes them from the marks, a word of
64 cells at a time, keeps the ones the list holds (`CellSpread::Is_Beyond_Table`) and sorts them into the order of
the list (`CellSpread::Sort_Nearest_First`): nearest first, and cells of one distance row by row. `Collect_Cell_Hits`
visits only those. The marks pass now takes the part of each row inside the radar area from `Map.Radar_Span` and
does not test each cell for it. It still reads every such cell once, because a cell's overlay is known only from the
cell.

`OPENYR_SPREAD_CHECK=1` walks the whole list as before, logs `CELL SPREAD CHECK DIFFERENCE` for an unmarked cell
that has something for the blast, and logs it when the marked cells do not come in the order of that walk.
`tests/cellspread` compares the order of a chosen few cells with the whole list for radius 12, 20 and 225.

The slowest logic frame of each second on FCAPSULE had a median of 8.9 and 9.7 ms in the two runs before and 8.4
and 7.2 ms after. The worst 1% of frame times did not move: 10.0 ms before and 10.7 ms after, inside the spread
between runs. The slowest frames of the scene are single events that this round did not touch: a trigger that
changes the map and makes its zones again (about 28 ms of logic), a death weapon whose damage reaches many
structures (about 22 ms) and a trigger that shrouds the map (about 13 ms).

### Counts that walked every soldier

- `HouseClass::AI_Unit`, `AI_Infantry` and `AI_Aircraft` count, for each type a team still wants, the objects a team
  could recruit. They walked every vehicle, soldier or aircraft of the game for each computer house, even when no
  team wanted anything. `Deduct_Recruitable` (`house.cpp`) now ends the walk when no type is wanted any more.
- `BuildingClass::Overpowerer_Count` walked every soldier for each structure that is off or short of power. A
  soldier that targets the structure is on its referrer list ([Referrer lists](#referrer-lists)), so the count now
  asks that list when the lists are whole. `OPENYR_OVERPOWER_CHECK=1` counts over every soldier as well and logs
  `OVERPOWER CHECK DIFFERENCE`.

### Map-wide target scans

ETOTAL ran 92 map-wide scans in 500 frames, about 0.7 ms each. The samples put that time in the tests each
candidate must pass and in its value: the fire test (1.8% of logic), the weapon the scanner would use and the weapon
the candidate would use against it (1.5%), the rest of the threat value (0.5%), the height above ground (0.4%) and
the zone (0.4%). We found nothing in it that runs twice.

Putting the cheap rejections first (the alliance test before the zone and height tests) would save part of the
last two, but those tests look up the candidate's cell, and a lookup off the map moves the scratch cell, whose
location is game state. A candidate that is off the map would then leave it elsewhere. We left the order alone.
Less time here needs fewer candidates, which is the candidate index of
[PERF_REWORKS.md](PERF_REWORKS.md#rework-f-hot-data-arrays-and-indexes-for-logic).

### Open after this round

- `CellClass::Is_Cloaked`, 2.5% of the logic on both scenes: every object reads the cloak count of its cell on
  every frame. Most houses never cloak a cell, but the count is known only from the cell.
- `BuildingClass::Animation_AI`, 5% on ETOTAL and 7% on FCAPSULE: every structure sets the drawer and translucency
  of each of its animations on every frame.
- The candidates of the ring scans (`Evaluate_Cell`), 7% on ETOTAL and 17% on FCAPSULE: the fire test, the weapon
  choice and `Is_Close_Enough`.
- The map-wide target scans above.
- The marks of a large blast: one read of each cell of its square.
- An autotest run logs every trigger that springs. FCAPSULE springs about 16 a frame, and the log lines are 1.6% of
  its logic time in these measurements. A player's game does not write them.

## Animation writes, cell marks and allied candidates, December 2026

A fourth round on 2026-12-14 took the first three open items of
[the section above](#jumpjet-claims-shroud-tests-and-blast-walks-december-2026). Samples of the main thread gave
these shares of the logic samples before the round:

| What | ETOTAL | FCAPSULE |
|---|---:|---:|
| Ring scans: `Evaluate_Cell`, and the walk of the cells itself | 12.8% together | 13.8%, 4.1% |
| `BuildingClass::Animation_AI` | 5.2% | 7.6% |
| `BuildingClass::AI` itself, mostly `Update_Temporal_Anims` | | 4.4% |
| `TechnoClass::Update_Radar_Position` | | 6.5% |
| `CellClass::Is_Cloaked` | 3.0% | 3.9% |

We timed the nine scenes of [the set above](#a-set-of-scenes-at-a-4k-map-view-december-2026) again under the same
conditions and with the same method. The build before and the build after ran in turn, twice each, with at most one
other game on the PC. The table gives the mean of the two runs.

| Scene | Build | Frames a second | Frame | Logic | Draw | Present | Upload | Worst 1% |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Mental Omega Epsilon 22 "Unthinkable" (ETOTAL), the headline | before | 225 | 4.44 | 2.07 | 2.01 | 0.58 | 0.36 | 8.3 |
|  | after | 249 | 4.02 | 1.72 | 1.94 | 0.56 | 0.34 | 7.6 |
| The same, `GpuVoxels=yes` | before | 195 | 5.17 | 2.13 | 2.67 | 0.98 | 0.56 | 9.3 |
|  | after | 188 | 5.32 | 2.00 | 2.92 | 1.07 | 0.61 | 9.5 |
| Mental Omega skirmish c_battlecity, five computer players | before | 568 | 1.77 | 0.49 | 1.16 | 0.41 | 0.23 | 3.4 |
|  | after | 555 | 1.80 | 0.50 | 1.17 | 0.42 | 0.23 | 3.4 |
| Mental Omega Special Ops "Time Capsule" (FCAPSULE), large and dark | before | 230 | 4.36 | 2.49 | 1.31 | 0.38 | 0.23 | 9.4 |
|  | after | 248 | 4.07 | 2.22 | 1.30 | 0.39 | 0.23 | 9.6 |
| Mental Omega FBEYOND, the mission with the most ships | before | 429 | 2.33 | 0.94 | 1.21 | 0.39 | 0.23 | 3.9 |
|  | after | 445 | 2.25 | 0.85 | 1.22 | 0.40 | 0.22 | 3.8 |
| Mental Omega ENIGHT, a night mission | before | 333 | 3.01 | 1.34 | 1.37 | 0.40 | 0.25 | 5.6 |
|  | after | 366 | 2.73 | 1.16 | 1.29 | 0.38 | 0.24 | 4.4 |
| Mental Omega skirmish octagonymega, seven computer players | before | 561 | 1.78 | 0.84 | 0.72 | 0.26 | 0.16 | 3.5 |
|  | after | 550 | 1.83 | 0.89 | 0.72 | 0.26 | 0.16 | 3.5 |
| Stock Allied mission 7 (ALL07SMD) | before | 1,214 | 0.83 | 0.17 | 0.60 | 0.26 | 0.15 | 1.4 |
|  | after | 1,187 | 0.85 | 0.17 | 0.61 | 0.26 | 0.16 | 1.4 |
| Stock Soviet mission 7 (SOV07TMD) | before | 959 | 1.04 | 0.35 | 0.59 | 0.24 | 0.15 | 1.6 |
|  | after | 962 | 1.04 | 0.36 | 0.59 | 0.24 | 0.15 | 1.6 |

The logic time of the headline scene fell from 2.05 and 2.08 ms to 1.69 and 1.76 ms, and the time of its target
scans from 0.48 to 0.26 ms a frame. FBEYOND gave 0.96 and 0.93 ms of logic before and 0.84 and 0.86 ms after, ENIGHT
1.43 and 1.24 ms before and 1.16 and 1.17 ms after. FCAPSULE gave 2.39 and 2.59 ms before and 2.42 and 2.02 ms
after: its runs differ by more than the change, so we claim only the counts below for it. The row with
`GpuVoxels=yes` shows more draw time after, in one run of the two; this round changed nothing that draws, and a
third pair of runs gave 196 frames a second before and 216 after. The skirmish and stock mission rows show no
change we can claim.

The `hash` lines (one every 30 frames) of the four runs of each scene are the same. No run logged a GPU pass
fallback. Window pictures of ETOTAL and FCAPSULE at frames 400, 900, 1,500, 2,500 and 3,500 are the same file, byte
for byte, from the build before and the build after. One run of each scene with all four check switches of this
section set gave the same hash lines again and logged no difference.

### Animation writes of a structure

A structure gives its drawer and brightness, its translucency and its chrono state to each of its animations on
every frame (`Set_Anim_Drawer`, `Set_Anim_Translucency`, `Update_Temporal_Anims`). The values almost never change
from one frame to the next, and each pass read every animation of every structure.

The structure now remembers what it last wrote (`BuildingClass::AnimWrites`, not saved) and leaves a pass out when
it would write the same values to the same animations. Everything that stores an animation into `Anims[]` calls
`Forget_Anim_Writes`, and so does a load. `Set_Anim_Drawer` also set the translucency once for each animation; it
now does that once.

The drawer of a structure with a named palette was found by the name of its file, and the name was resolved
against the archives each time. `Kept_Palette_File_Name` (`custompalette.cpp`) keeps the answer for each name and
theater. Which file a name stands for can change only with the archives, so the kept names are dropped when
`MixFileClass::Retrieve_Generation` moves; every change to the list of archives or their cached data moves it.

`OPENYR_ANIM_WRITE_CHECK=1` runs every pass as before and logs `ANIM WRITE CHECK DIFFERENCE` when an animation
does not hold what the structure remembers.

`Animation_AI` fell from 5.2% to 4.1% of the logic samples on ETOTAL and from 7.6% to 6.6% on FCAPSULE, and
`BuildingClass::AI` itself from 4.4% to 3.1% on FCAPSULE. Most of what is left is not the writes: it is the first
read of the structure and of its cell in the frame.

### Cloak and sensor marks of a cell

Every object asks on every frame whether its cell is cloaked for its house, and a cloaked one whether a sensor
covers it. Both answers come from counts in the cell, one for each house, and most maps have none at all.

The map now keeps one bit for each cell with any cloak count and one for each cell with any sensor count
(`CellCloakBits` and `CellSensorBits`, `map.h`). `MapClass::Is_Cloaked` and `MapClass::Is_Sensed` answer "no" from
a clear bit and read the cell only when the bit is set, or when the location has no cell: such a location is
still looked up as before, so the scratch cell for locations off the map moves as it did. The cell's
`Add_Cloak`, `Remove_Cloak`, `Add_Sensor` and `Remove_Sensor` note the change (`Note_Cell_Cloak`,
`Note_Cell_Sensor`). A load and everything that invalidates the occupancy filter invalidate the marks, and they are
made again when next asked.

`OPENYR_CELL_MARK_CHECK=1` reads the cell behind every answer and logs `CELL MARK CHECK DIFFERENCE`.

The cloak test fell from 3.0% to 1.0% of the logic samples on ETOTAL and from 3.9% to 1.4% on FCAPSULE. The gain is
smaller than that:
the test was the first read of the object's cell in a frame, and the wait for the cell moved to the next reader,
the local radar test. That is what [the loads of the next object](#loads-ahead-of-the-next-object) are for.

### Cells of allies in a ring scan

A ring scan visits the cells around the scanner and evaluates every object in them. Near a base nearly all of
those objects belong to the scanner's house or its allies, and each one went through the tests of a candidate
before the alliance test refused it.

The map now keeps, for each cell, a set of the houses that may own something in it (`CellOwners`, `map.h`). The
set is never too small: `CellClass::Occupy_Down` adds the owner of what enters (`Note_Cell_Owner`), nothing is
taken out when an object leaves, and a change of owner invalidates all sets, as does everything that invalidates
the occupancy filter. An invalid filter is filled with every house. A cell that a scan evaluates in vain gets its
exact set back from its two occupier lists (`Read_Cell_Owners`), so the sets do not only grow.

`Scan_Threats_Ring` passes over a cell whose set lies within the scanner's allies. That holds only for a scanner
that refuses every ally (`Scan_Passes_Allied_Cells`): not a healer, not a renovator, not an `AttackFriendlies`
type, not a berserk object and not a mind-controlled passenger.

`OPENYR_CELL_OWNER_CHECK=1` evaluates the passed cells as well and logs `CELL OWNER CHECK DIFFERENCE` when one
yields a target, when the evaluation moves the scratch cell, or when a cell holds an owner its set lacks.

On ETOTAL the candidates of the ring scans fell from 2,912 to 17 a frame, and the ring scans from 0.28 to 0.07 ms.
On FCAPSULE, where the houses near the player are not allies of each other, they fell from 2,263 to 1,044.

### Allied candidates of the other scans

The map-wide scans, the air scans and the cells the filter does not pass still meet allies.
`Passes_Before_Disguise_Roll` ran the zone test, the height test, the weapon choice and the fire test on each
before the alliance test. [The round before](#map-wide-target-scans) left that order alone, because a test that
looks up a cell off the map moves the scratch cell.

`TechnoClass::Refuses_Ally_Unread` now names the case in which none of the earlier tests reads the map: the
candidate is not on a bridge when a zone is asked, the scanner's type has no `LandTargeting=2`, and the candidate
is not cloaked. Every test ahead of the alliance test can only refuse, so in that case an ally is refused at once.
The same scanners as above are left out, and so is an engineer's scan.

`OPENYR_ALLY_CANDIDATE_CHECK=1` runs the tests for those candidates as well and logs
`ALLY CANDIDATE CHECK DIFFERENCE` when one passes or the scratch cell moves.

### Loads ahead of the next object

The logic loop gives each object its turn in the order of the logic list, and the objects lie far apart in
memory: a structure is 2.7 KB, a vehicle 2.6 KB, a cell 0.7 KB. The samples showed the wait for that memory at the
first reads of each turn, in whichever function came first.

The loop now asks the processor for the first part of the object two turns ahead, and for the rest of the object
one turn ahead together with the cell it stands in (`Prefetch_Object_Start`, `Prefetch_Object_Rest`, `logic.cpp`).
These are loads only: nothing is computed from them, and a location with no cell is not looked up. In five pairs
of runs on ETOTAL and five on FCAPSULE the build with the loads had the lower logic time in four of each, by about
5%.

### The single slow frames of FCAPSULE

We read the three slowest frames of the scene and changed none of them:

- A trigger resizes the map (44 ms in that frame). All cells get their attributes again, all subzones are reset,
  and the radar is made again with the local radar test for each cell. This is the work the resize asks for.
- A death weapon reaches many structures (22 ms): walls that fall reset zones, structures leave the map, and their
  animations are sorted into the draw list.
- A trigger shrouds the map (13 ms) in the frame of a scripted zoom, with a refresh of the whole radar.

Each happens once in the mission. A zone reset that waits for the end of the frame, so that several fallen walls
cost one reset, is the change we would try first; it needs proof that nothing asks a zone in between.

### Open after this round

- The candidates that are not allies: on FCAPSULE the ring scans still evaluate 1,044 objects a frame, about 10%
  of its logic, in the weapon choice, `In_Range` and the fire test.
- `BuildingClass::Update_Anim_Appearance`, about 5% on FCAPSULE: the brightness of the structure's cell and the
  tint are worked out on every frame before the writes above are left out.
- `TechnoClass::Update_Radar_Position`, 5% on ETOTAL and 9% on FCAPSULE: the local radar test and what is left of
  the shroud test.
- `TechnoClass::AI` itself, 5% to 6% on both scenes, spread over some thirty tests that are nearly always false.
- The map-wide target scans and the marks of a large blast, as before.

## Weapon refusals and the draw side, December 2026

A fifth round on 2026-12-14 took the open items of
[the section above](#animation-writes-cell-marks-and-allied-candidates-december-2026). We sampled the main thread
first. The shares of the logic samples before the round:

| What | ETOTAL | FCAPSULE |
|---|---:|---:|
| The logic loop itself: the loads ahead of the next object | 5.8% | 8.4% |
| `TechnoClass::AI` itself | 3.5% | 4.3% |
| `TechnoClass::Update_Radar_Position` | 4.5% | 7.8% |
| of it `MapClass::In_Local_Radar` | 1.5% | 2.2% |
| The candidate tests of the target scans (`Passes_Candidate_Tests`) | 5.7% | 9.9% |
| of them `Is_Close_Enough` | 1.0% | 2.7% |
| `BuildingClass::Update_Anim_Appearance` | 1.4% | 2.9% |
| `BuildingClass::Cloaking_AI` | 1.6% | 2.9% |

The largest single line was not one of the open items: it was the wait in the logic loop that
[the loads ahead of the next object](#loads-ahead-of-the-next-object) had moved there.

The 9 scenes, as in the sections above (3840x2160, furthest zoom a player can reach, no input, hidden, two runs
of each build in turn). No regress ran; one or two game copies of other work ran beside each run, and the same
build differed by up to 10% between its two runs, so differences of that size in this table are the load and not
the change. The state hashes are the same on every scene.

| Scene | | fps | ms/frame | logic | draw | present | upload | p99 |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Mental Omega Epsilon 22 "Unthinkable" (ETOTAL), the headline | before | 200 | 5.03 | 2.24 | 2.37 | 0.66 | 0.41 | 8.9 |
|  | after | 211 | 4.77 | 2.10 | 2.26 | 0.64 | 0.39 | 9.0 |
| The same, `GpuVoxels=yes` | before | 167 | 5.97 | 2.32 | 3.22 | 1.16 | 0.68 | 10.2 |
|  | after | 184 | 5.46 | 2.10 | 2.96 | 1.07 | 0.61 | 9.6 |
| Mental Omega skirmish c_battlecity, five computer players | before | 525 | 1.91 | 0.55 | 1.22 | 0.44 | 0.24 | 3.7 |
|  | after | 512 | 1.95 | 0.57 | 1.25 | 0.45 | 0.24 | 3.7 |
| Mental Omega Special Ops "Time Capsule" (FCAPSULE), large and dark | before | 226 | 4.42 | 2.46 | 1.40 | 0.41 | 0.24 | 9.4 |
|  | after | 218 | 4.67 | 2.58 | 1.48 | 0.43 | 0.26 | 9.3 |
| Mental Omega FBEYOND, the mission with the most ships | before | 392 | 2.56 | 1.01 | 1.35 | 0.44 | 0.25 | 4.1 |
|  | after | 435 | 2.30 | 0.88 | 1.23 | 0.39 | 0.22 | 3.7 |
| Mental Omega ENIGHT, a night mission | before | 290 | 3.47 | 1.52 | 1.60 | 0.47 | 0.30 | 5.9 |
|  | after | 291 | 3.45 | 1.50 | 1.59 | 0.46 | 0.30 | 5.9 |
| Mental Omega skirmish octagonymega, seven computer players | before | 477 | 2.10 | 1.05 | 0.80 | 0.29 | 0.17 | 4.1 |
|  | after | 497 | 2.04 | 1.02 | 0.78 | 0.28 | 0.17 | 3.8 |
| Stock Allied mission 7 (ALL07SMD) | before | 1,034 | 0.97 | 0.21 | 0.68 | 0.29 | 0.18 | 1.6 |
|  | after | 1,155 | 0.87 | 0.18 | 0.62 | 0.26 | 0.16 | 1.5 |
| Stock Soviet mission 7 (SOV07TMD) | before | 849 | 1.18 | 0.42 | 0.65 | 0.27 | 0.16 | 1.9 |
|  | after | 835 | 1.20 | 0.42 | 0.66 | 0.27 | 0.16 | 2.0 |

To get under that spread we ran the two builds on the same scene at the same moment, six pairs a scene, start
order swapped: the logic time after against before was 0.96 on FCAPSULE (0.87 to 1.02 over the pairs) and 1.02 on
ETOTAL (0.94 to 1.13), where the change has nothing to act on. The gain of this round is small: about 3% of the
logic on FCAPSULE.

### The weapon's refusals ahead of the range test

We counted which test refuses each candidate of a target scan over the 2,500 frames. On FCAPSULE 1,060 candidates
a frame reach the tests, and 790 of them end at one test: the warhead of the weapon chosen against the candidate
does not acquire its armor. Nearly all belong to the scans of one type, the Magnetron (`MAGNET`) of the house
that holds the base. Its scans do not refuse allies, so the structures of its own base are candidates too, and all
of them stand within its range. Each one went through the range test, with the line of fire, before the warhead
refused it. [The section above](#open-after-this-round-2) took these candidates for objects of other houses; most
are not.

`Passes_Candidate_Tests` now asks the weapon first (`Weapon_Acquires`: the warhead's passive acquire and the
weapon's Phobos target filters) and the range second (`Is_Within_Scan_Range`), when that order leaves the same
state. A read of the map at a location with no cell moves the scratch cell, and a saved game holds where it is.
So the new order is used only when neither test can move it: the scanner and the candidate each stand on a cell,
at their position and at their centre (`Stands_On_Cells`, `MapClass::Holds_Cell`), and the projectile is not one
that walls, cliffs or the ground stop, since such a shot reads the cells along its line (`Range_Test_Reads_Line`).
The cells are looked for before the weapon is chosen, because the range test reads the candidate's cell before
that. Only scans at the weapon's own range (a range of zero) with a weapon use it. Both tests only refuse, so a
candidate passes or fails as before.

`OPENYR_ACQUIRE_ORDER_CHECK=1` runs the range test for every candidate the weapon refused first and logs
`ACQUIRE ORDER CHECK DIFFERENCE` when it moves the scratch cell.

On FCAPSULE the candidate tests fell from 9.9% to 7.3% of the logic samples and `Is_Close_Enough` from 2.7% to
1.1%. ETOTAL has few such candidates (two a frame) and shows no change from this.

### A third step of loads, tried and left

The logic loop asks for the first part of the object two turns ahead, and one turn ahead for the rest of it and
for its cell. To find the cell it reads the cell array (one pointer for each of 262,144 locations), and that read
waits for memory itself: 3.5% of the logic samples on FCAPSULE and 2.1% on ETOTAL sit on it.

We tried loads in three steps, each one turn after the one before, so that no step reads what was asked for in the
same turn: the first part of the object three turns ahead, the rest of it and the entries of the cell array two
turns ahead, the cells one turn ahead. A structure also got the ground level of the cell under its centre, which
its radar test (`MapClass::In_Local_Radar`) reads. In the samples the wait on the cell array fell to 0.3% on
FCAPSULE, the loop itself from 8.4% to 6.4% and `In_Local_Radar` from 2.2% to 0.9%.

The timed runs did not follow the samples. With the two builds running the same scene at the same moment, four
pairs a scene, the logic time with the three steps against the time without them was 0.98 on ETOTAL, 1.00 on
FCAPSULE, 1.02 on ENIGHT and 1.00 on octagony; a variant that looks each cell slot up once gave 0.99, 1.01, 1.00
and 0.96. That is inside the spread of the pairs. The wait moved out of the loop's own line and the cost stayed:
the loop already asks for some 43 lines of memory for a structure or vehicle and 11 for its cell each turn, and
more requests per turn do not arrive sooner. We left the loop as it was. The work is kept on the branch
`perf-1214b-loads`.

### What we measured and left

- `TechnoClass::Update_Radar_Position`, 4.5% on ETOTAL and 7.8% on FCAPSULE. Apart from the height of the cell
  under a structure's centre no single read waits. The cost is the number of small tests for each of 2,800 to 4,600 objects a frame, about 80 ns an object. To
  leave the routine out for an object we would have to know that none of its inputs changed: the shroud of three
  cells, the local view, the cloak and fog state, the sensors, the radar's size and the house's alliances. We
  found no key for that which is small enough to trust.
- `BuildingClass::Update_Anim_Appearance`, 2.9% on FCAPSULE: 1.8% is `Anim_Converter`, the palette and tint of
  the structure, worked out before the kept writes are compared. It reads the shroud for a tinted structure, so
  leaving it out is exact only for a structure with no tint and no animation at all.
- `TechnoClass::AI` itself and `BuildingClass::Cloaking_AI`: the samples are spread over the whole routine.
  0.5% of the 4.3% is the call that fetches the type (`TClass`, two virtual calls each time).
- Small accessors that are not inline (`Techno_Type_Class`, `Get_Coord`, `Fetch_RTTI`, `Center_Coord`,
  `BuildingTypeClass::Height`, `Get_Mission` and about thirty more) hold 13% of the logic samples on ETOTAL and
  18% on FCAPSULE between them. This is what the profile-guided build removes
  ([PERF_REWORKS.md](PERF_REWORKS.md#profile-guided-and-link-time-build)); these runs use the plain build.
- Heap allocation in the logic is below 1% on both scenes.

### The draw side of ETOTAL

Drawing now costs as much as the logic on the headline scene. Samples of the draw (present left out) on ETOTAL,
as shares of the draw samples:

| What | Share |
|---|---:|
| The map view (`Tactical::Render`) | 74% |
| of it the walk of the objects (`Tactical::Draw_Objects`) | 61% |
| Vehicles (`UnitClass::Draw_It`), nearly all voxel work | 24% |
| of them the voxel shadows, kept and drawn | 11% |
| Infantry | 7.4% |
| Animations | 6.1% |
| `Draw_Post_Render` (health bars, pips, lines) | 5.1% |
| The depth adjustment of each object (`Draw_Z_Adjust`) | 4.9% |
| The lights of structures (`BuildingLightClass::Draw_It`) | 4.4% |
| The walk itself (`Draw_Objects`, own time) | 4.0% |
| Terrain tiles | 4.0% |
| The copy to the visible surface (`Update_Visible_Surface`) | 5.0% |
| Messages and text labels (the bit font) | 4.6% |
| Sidebar, nearly all of it the radar | 3.7% |
| Sidebar panels | 2.8% |
| The key fill of the map layer (`Fill_Map_Layer_Key`, a `Fill_Rect`) | 3.4% |

By function, the largest self times are `XSurface::Fill_Rect` (5.1%, two thirds of it the key fill), the walk in
`Draw_Objects` (4.0%), the lookup of an atlas image by pointer (`Atlas_Image`, 3.5%), `Draw_Tile` (3.4%),
`VoxelLibrary::Render_Shadow` (3.0%), `Draw_Depth_Glow_Line` (3.0%, the structure lights) and
`CellClass::Get_Height` (2.6%, asked for the height of each object above the ground).

The present took a quarter of the samples of draw and present together. Of its samples 19% compare bytes to find
what changed (`Bytes_Equal`), 11% are the texture update, 10% the write watch, 8% `Gpu_Blit_Order` and 6% a copy.

### Open after this round

- The draw side of ETOTAL: the voxel shadows of vehicles (11% of the draw), the depth adjustment of each object
  (4.9%), the text of the messages and labels (4.6%), the atlas lookup (3.5%) and the key fill of the map layer
  (3.4%).
- `MapClass::Nearby_Location` from `FootClass::Approach_Target`, 3.4% of the logic on ETOTAL: about one call a
  frame, and each reads some 1,150 cells before it finds a clear one.
- The loads of the logic loop (5.8% and 8.4% of the logic): which of the 43 lines of an object and 11 of a cell
  an AI turn reads. Fewer requests are the way on; a third step was not.
- The weapon choice for the candidates of a scan (`What_Weapon_Should_I_Use`, 2.4% to 3.2%), which the new order
  still runs for each candidate; and the type fetch (`TClass`) kept in the object.
- `Update_Radar_Position` and `Update_Anim_Appearance`, as above; the map-wide target scans and the marks of a
  large blast, as before.

## Action lines of a large group, December 2026

An order to a large selection at the furthest zoom dropped the game to about 17 pictures a second for the 25
frames the action lines show. Each line was recorded as runs of 64 pixels, and each run took its bounding
rectangle in the pass's pixel arena, up to 64 by 64 bytes. The lines of 390 units across a 3840x2160 view filled
the arena past its 16 MB limit, so the GPU refused each of those passes (`GPU_RENDER ... arena size`) and the
software drew them.

A plain sloped line is now one solid fill drawn as a parallelogram ([GPU_MAP.md](GPU_MAP.md#limits)), which takes
no arena room. `tests/autotest/perf-mass-move-lines.txt` is the scene: 390 selected units on XMP04T8 at 3840x2160
with `ZoomOutView=4K`, ordered across the view twice. Three runs each, 2026-12-17; the frame interval is 22.22 ms
when the game keeps its pace:

| 26 game frames after the order | Before | After |
|---|---|---|
| Frame interval, first order, average / worst run | 40.6 / 85.4 ms | 22.3 / 26.5 ms |
| Frame interval, second order, average / worst run | 60.8 / 104.0 ms | 22.3 / 24.7 ms |
| Longest time between presents, first / second order | 67.2 / 90.7 ms | 28.2 / 16.0 ms |
| Presents in the window, first / second order | 27 / 27 | 121 to 141 / 104 to 118 |
| `draw.total` in the second after the second order, average | 57.3 to 58.8 ms | 1.97 to 2.34 ms |
| `draw.gpumap` in that second, average | 44.4 to 45.8 ms | 0.01 ms |
| `draw.overlay` in that second, average | 5.2 to 5.4 ms | 0.00 to 0.01 ms |
| Passes drawn in software | 25 for each order | 0 |

The frame that takes the order still has one long logic step, 11 to 24 ms in these runs, for the routes of 390
units; it is the same before and after.

## Move orders to a very large selection, December 2026

One move order to a very large selection made a single long game frame. gamemd searches every unit's path in the
frame the order takes effect: `FootClass::Basic_Path` (0x4D3920) searches when the locomotor asks, with no limit on
the searches of a frame and no queue, and only a failed search waits `PathDelay` before the next. A path holds 24
steps, so a long way is searched again about every 24 cells and the group stays busy after the order. We do the same.

`tests/autotest/path-mass-order.txt` is the scene: 1,521 selected units on XMP04T8 at 3840x2160, ordered four times.
Its first order made 1,239 searches in one frame. The last order goes to a place 379 of 1,297 units cannot reach, and
each of those searched everything it could reach before it gave up. The time went to:

- the entry test of each neighbour cell, through `Can_Enter_Cell`, 48% of the game logic after the orders; a software arctangent in the test for two vehicles that meet head on was 19% by itself;
- cells the search had already visited, which were still tested in full;
- the open list, whose entries were 24 bytes and were swapped at each step of the sort;
- the line of units that wait one behind the other, followed anew from every unit in it, about 11%;
- searches for a goal out of reach, one full search for each unit.

What we changed leaves every path as it was:

- `AStarClass::Read_Step_Rules` reads once for a search what the entry test asks of the mover. `Enter_Verdict` answers for an empty cell from those and the terrain, and asks only `Occupied_Cell_Verdict` of an occupied one. Trains, tunnellers, units held to a land type and cells with a tunnel take the whole `Can_Enter_Cell`.
- A cell this search has visited is passed over before the corridor and entry tests, unless it is the goal or a recorder is running.
- The fields of `CellClass` that a search reads lie together, and a cell's visit stamp and cost lie side by side.
- An open-list entry is 8 bytes, and `PriorityQueueClass::Heapify` sinks a hole in place of swapping, in the same order. The straight-line distance comes from a table.
- `Moving_Chain_Length` keeps the length of each line of waiting units for the length of one search.
- Units that cannot reach the same goal share the proof of it (`AStarClass::UnreachedGoal`). It is the closure of [Failed path searches](#failed-path-searches), made after two failed searches of 200 cells or more to one goal by one type of unit. It holds for any start inside the closure. A start outside it, or a refused step that is open to this unit, adds the cells it leads to, and the proof falls only when they reach the goal. Eight goals are kept; a goal whose proofs go unused waits twice as many failures each time.

Worst game frame in ms, 2026-12-24, with zero to two other test games on the PC. The mass order has three runs of each
build (the range; one run of the new build beside a compile gave 147 and 164), the others one or two. On ETOTAL the order
goes to 136 selected units.

| Scene | Before | After |
|---|---:|---:|
| 1,521 units, first order | 208 to 215 | 111 to 114 |
| 1,521 units, four orders | 440 to 475 | 111 to 114 |
| The same on two processors, first order / four orders | 217 / 458 | 116 / 128 |
| ETOTAL, frames 1,499 to 2,199 | 52 | 28 |
| The same on two processors | 48 | 28 |
| 1,521 units with `ParallelPaths` and 8 threads, first order / four orders | | 50 / 78 |

The searches of the first order's frame took 301 ms and take 85 to 97 ms, and all 54,880 searches of the run took 18.4 s
and take 6.1 s, on a busier PC. The frame of a mass order is still about five normal frames of 22 ms long.

The paths of 73 test scripts, 1.01 million searches, were compared line by line between the two builds, with their cost,
length, moves and heights, and none differed. The scripts include Mental Omega missions, bridges, tunnels, walls going
up, hover, amphibious and naval units, harvesters and teams.

`OPENYR_ASTAR_CHECK=1` also runs the whole entry test beside every shortened one and logs `AStar cell check: DIFFERENCE`
for any that differs. `OPENYR_PATHFAIL_CHECK=1` also runs the real search beside every use of a shared proof.

What did not help or was left out:

- A proof that was dropped when a refused step opened was hardly used: in a moving crowd some step always opens. It grows now.
- Searching ahead on several threads and checking each result in order was not built. A search in a crowd reads the cells the units before it have just moved in, so most results would be thrown away, and a PC with two processors gains nothing.
- `ParallelPaths` shortens the frame further, but its paths are not the original game's, so it stays a rule of the match that is off by default.

## The draw side of the slow missions, December 2026

The second round of 21 December took the draw side of the missions the sweep found slowest. The view is the
furthest a player reaches, 3840x2160, with `GpuRender=yes` and `GpuVoxels=no`. Another game ran on the machine
during every run, so the rates are lower than on a quiet machine and we report only differences that held in each
pair of runs. The sweep script zooms out at frame 1200 and reports to frame 3200.

### The round as a whole

Two runs each of the build before the round and the build after it, alternated, 2026-12-21. The averages are of
the reports from frame 1400 on.

| Sweep | Pictures a second, before | After | `draw.total` before | After | Software passes before | After |
|---|---|---|---|---|---|---|
| EHEAD | 175 / 167 | 254 / 259 | 3.56 / 3.74 ms | 1.90 / 1.84 ms | 388 / 388 | 0 / 0 |
| ERAGE | 239 / 237 | 321 / 326 | 3.23 / 3.23 ms | 1.70 / 1.67 ms | 609 / 609 | 0 / 0 |
| SFATAL | 117 / 118 | 134 / 137 | 4.46 / 4.39 ms | 3.45 / 3.41 ms | 0 | 0 |
| EGODSEND | 158 / 174 | 187 / 192 | 3.69 / 3.37 ms | 2.87 / 2.82 ms | 0 | 0 |
| AHYST | 290 / 289 | 275 / 284 | 1.82 / 1.83 ms | 1.90 / 1.85 ms | 0 | 0 |

AHYST has none of the causes below in view; its difference is within what the other load on the machine gives.

### Cloak ripple blends

A vehicle of another house is drawn with one of twelve ripple blends in the last quarter of cloaking or
decloaking. Those blends had no description for the GPU, so each pass with one fell back to the software
(`blit not described`) and the tile-layer copy ran for 30 passes after it. The earlier sweep logged 2,527 such
passes: 609 in ERAGE, 388 in EHEAD, 341 in SHAND, 212 in EFOCUS, 205 in ETACI and 98 in ARELE. In those windows
the draw took 11 to 14 ms where it otherwise takes about 2.

The blends are now described as the plain depth-tested blends, whose picture they draw
([GPU_MAP.md](GPU_MAP.md)). The six missions above logged no software pass in a sweep each.
`tests/autotest/gpu-cloak-blits.txt` and `gpu-cloak-passes.txt` hold the scene.

The table under "The round as a whole" has the rates of EHEAD and ERAGE.

### A full atlas

The atlas of shape and vehicle pictures held 8 MB. EHEAD adds 700 to 1,000 pictures, 7.6 MB, every 50 frames,
all of them different, so the atlas fills and is emptied about that often. In the pass that filled it every
picture was copied into the pass's arena, the ones the atlas held too. On Soviet 23 (SFATAL) at the hardest
difficulty, at the 7120x4005 view that only Debug mode reaches, that copy passed the limit of a pass and the
software drew the frame (`arena size`). At 3840x2160 the same 4,500 frames had no such pass before or after.

A pass that fills the atlas now copies only the pictures the atlas does not hold.
`tests/autotest/gpu-atlas-full.txt` fills a small atlas: 109 of 152 image blits still read from it, where 27 did.

| SFATAL, hardest, one run each | Before | After |
|---|---|---|
| Debug-mode view, pictures a second at frame 2000 / 3000 / 4000 | 25.4 / 28.5 / 25.5 | 49.8 / 56.5 / 60.7 |
| Debug-mode view, software passes in 600 | 21 to 29 | 0, once 1 |

### Buildings and terrain objects of the redrawn areas

The tile layer redraws the buildings and terrain objects of each dirty area, and for each area it walked the
whole ground layer twice. EGODSEND has three `GAGAP` and five `NASAM` buildings in view whose pictures change
every frame, eight areas a frame.

`Tactical::Render_Buildings` and `Render_Terrain` now collect the ground objects near the areas once and test
each area against those (since [one walk for both](#one-walk-of-the-ground-objects), `Ground_Objects_In`). Two runs each, alternated:

| EGODSEND sweep | Before | After |
|---|---|---|
| `draw.terrain`, average | 1.61 / 1.60 ms | 1.02 / 1.18 ms |
| `draw.total`, average | 3.59 / 3.56 ms | 2.98 / 3.26 ms |
| Pictures a second | 162 / 164 | 183 / 166 |

On SFATAL `draw.terrain` went from 0.95 / 0.92 to 0.79 / 0.86 ms.

### Highlight mask rows of a whole redraw

A redraw of the whole tile layer writes the highlight mask of every shape it draws, and a shape without a
highlight writes zeros. `Apply_Mask_Shape` was 22 to 24% of the draw samples of such a redraw. It now skips a row
that holds no value, since zeros change nothing there; it is 6% of the samples, and the redraws of a script that
changes the zoom every six frames on ETOTAL took 665 and 687 samples where they took 829.

### The voxel picture buffer

SFATAL rendered about 800 voxel bodies a second at this view: 344 for pictures the cache did not hold and 383 for
types with `DisableVoxelCache=yes`. The buffer of 8 MB filled every 800 frames, each time dropping 2,000 to 2,400
body pictures, about 600 shadows and 400 to 700 turreted vehicle pictures.

The buffer is now 32 MB. Two runs each, alternated; the second run after the change shared the machine with a
heavier load, as its logic time shows:

| SFATAL sweep | Before | After |
|---|---|---|
| `voxel miss` a second | 344 / 316 | 54 / 31 |
| `draw.voxels`, average | 1.16 / 1.23 ms | 0.38 / 0.55 ms |
| `draw.total`, average | 4.29 / 4.54 ms | 3.55 / 5.36 ms |
| `logic`, average | 3.50 / 3.83 ms | 3.24 / 6.05 ms |
| Pictures a second | 121 / 111 | 137 / 87 |

### The single slow draw frames

A draw of 50 to 130 ms is a redraw of the whole tile layer. Of 72 in the earlier sweep, 57 were the zoom change
of the script itself. We found these causes of the others:

- A scripted camera move with `ScriptedCameraZoom=yes` sets the view to 1600x900 and back, in 13 missions.
- The shroud growing back, once a minute, in missions with `ShroudGrow=yes` (SARCHE at frames 1800 and 2700,
  124 ms). `DisplayClass::Encroach_Shadow` asks for the whole view. `Shroud_Cell` did not flag the cell it shrouds
  then; it does since the gap generators' pass (`gapshroud.cpp`) redraws only the cells it closes.
- A step of the ambient light that brightens the kept layer by more than the fade allows (AINSOMNIA).

### Open after this round

- The types with `DisableVoxelCache=yes` are still rendered about 400 times a second on SFATAL; a body that turns
  never repeats its inputs.
- The atlas on EHEAD is emptied every 50 frames. Keeping the pictures used last would save the copies of the next
  pass. A larger atlas needs the picture offsets as integers in the shader.
- The shroud growing back could register only the cells it shrouds, with their shroud refreshed.
- `Draw_Tile` is the largest part of a whole redraw, 25% of its samples.

## Game logic on missions beyond Epsilon 22, December 2026

On 2026-12-21 we timed the openings of all 97 Mental Omega missions and long runs of the finales, and took the
missions whose logic was most expensive: ASOMNIA, ARELE, SFATAL, FCAPSULE and FREMNANT. The conditions are those
of the headline: 3840x2160 map view at the furthest zoom a player can reach, no input, hidden window, no frame
limit, default settings, with `ScriptedCameraZoom=no` so that a mission's own zoom does not change the view. Each
opening is timed over frames 1,200 to 3,200. Minecraft and two to five other games and compilers ran on the PC,
so the build before and the build after ran in turn (before, after, after, before, twice), and a difference
counts only when it holds in every round. The table gives the mean of the four runs of each build; times are ms a
game frame.

| Mission | Build | Frames a second | Frame | Logic | `frame.pathfind` | Draw |
|---|---|---:|---:|---:|---:|---:|
| ASOMNIA | before | 186 | 5.38 | 3.68 | 1.97 | 1.37 |
| | after | 288 | 3.48 | 1.90 | 0.27 | 1.30 |
| ARELE | before | 118 | 8.49 | 2.89 | 0.38 | 5.10 |
| | after | 123 | 8.15 | 2.69 | 0.37 | 5.04 |
| SFATAL | before | 121 | 8.25 | 3.56 | 0.65 | 4.13 |
| | after | 121 | 8.30 | 3.58 | 0.60 | 4.21 |
| FCAPSULE | before | 192 | 5.22 | 2.53 | 0.03 | 2.13 |
| | after | 204 | 4.91 | 2.33 | 0.03 | 2.08 |
| FREMNANT | before | 215 | 4.65 | 1.83 | 0.06 | 2.48 |
| | after | 210 | 4.77 | 1.85 | 0.06 | 2.60 |

The logic of the four runs before and the four after was 3.60 to 3.82 against 1.82 to 1.96 ms on ASOMNIA, 2.77
to 3.00 against 2.67 to 2.71 on ARELE and 2.43 to 2.65 against 2.23 to 2.41 on FCAPSULE. On SFATAL (3.37 to 3.72
against 3.33 to 3.80) and FREMNANT the runs of the two builds overlap: the opening of FREMNANT has none of the
cases below, and on SFATAL only `frame.pathfind` fell. The `hash` lines (one every 100 frames) of the eight runs
of each mission are the same.

Six changes leave the game state the same.

### Failed searches of units that avoid threats

On ASOMNIA two computer miners stand outside the map's playable area and cannot reach their ore. Each asked for a
path about every seven frames, and each search read 23,500 cells before it failed: 50% of the logic. The table of
[failed path searches](#failed-path-searches) refused them because a miner avoids threats.

The threat map enters a search in two places: the zone corridor, and the smoothing of a path that was found. A
failed search has no path to smooth, and the closure proof does not use the corridor: it shows that no step the
unit may take leads to the goal. So a unit that avoids threats now gets a record with the closure proof alone,
under a key that says it avoids threats. `PathFailCache::Drop_Exact` leaves the cells of the exact replay out of
such a record.

With `OPENYR_PATHFAIL_CHECK=1` the real search ran beside 800 skipped requests on ASOMNIA: none found a path,
drew a random number or wrote other log lines. `tests/pathfailcache` covers a record that is kept by its proof
alone.

### The refused steps in cell order

On SFATAL three soldiers ask for a path every frame and every request is skipped by its closure proof. The proof
holds while each step it was refused is still refused, and 3,500 to 5,100 of the steps of each record lead into a
cell with a structure or a wall, so each is asked of `Can_Enter_Cell` again: 17% of the logic, most of it waiting
for the cells to be read.

The refused steps of a record are now sorted by the cell they lead into, so the steps into one cell follow each
other, and the check fetches the cells of the step twelve ahead. In four runs of each build `frame.pathfind` was
between 0.61 and 0.76 ms before and 0.56 or 0.57 ms after, and its share of the logic 18.3% before and 16.7%
after in every run. In the
table above the fall is 0.65 to 0.60 ms, inside the spread of the logic as a whole.

### The sort position of a sorted layer insert

`LayerClass::Sorted_Add` puts an object in front of the first object that sorts after it. The comparison worked
out the new object's `Sort_Y` again for every object it passed, and `ObjectClass::Sort_Y` called `Render_Coord`
twice. The new object's value is now read once, and `Sort_Y` reads the coordinate once. The search and the order
of the layer are the same.

On ARELE an attached effect of the XPCV ends and starts again every frame and makes a new MCVMARK animation each
time, so the sorted insert was 8.2% of the logic. `LayerClass::Submit` fell from 4.1% to 1.3% of the logic samples
on FCAPSULE. It is still 5% late in FREMNANT: the walk over the layer is as long as before.

### The light levels of an ambient light step

Each step of an ambient light change calls `CellClass::Recalc_Light` for every cell, and each call asked
`IonStormClass` for the level and ground light twice. `DisplayClass::Update_Cell_Colors` now reads the two values
and the scaled ambient light once and passes them to `CellClass::Recalc_Light(int, int, int)`. On FCAPSULE the
step fell from 5.7% to 3.7% of the logic samples.

### A team's recruits

`TeamClass::Recruit` works out the distance of every soldier, vehicle or aircraft in the game and then asks
`Can_Add`, which refuses another house's object. The house is now tested first. `Can_Add` and the distance change
nothing, so the team takes the same members. In frames 12,000 to 16,500 of ETOTAL on the hardest difficulty,
`TeamClass::Recruit` fell from 6.8% to 2.7% of the logic samples and `frame.teams` from 0.45 to 0.22 ms; the 18
`hash` lines of the two runs (one every 1,000 frames) are the same.

### Stopping an audio stream

A trigger that speaks an EVA line while another is playing stops the first stream. `AudioFeederClass::Detach`
then waited for the feeder thread to close the stream's producer, and the feeder sleeps 16 ms between passes: 11
ms of a 15 ms logic step at frame 1,381 of EHEAD and at frame 2,534 of FCAPSULE. `Detach` now wakes the feeder
and waits on a condition variable for its pass. With the change the samples of the EHEAD opening show no slow
step at the speech trigger. `tests/audiostream` times nine detaches against the period.

### Single slow logic steps

We read the slowest logic steps of the openings with the sampling profiler and changed only the audio stop:

- EMIGDAL frame 1,715 (27 ms), FREMNANT frame 1,710 (45 ms) and FCAPSULE frame 2,114 (34 ms) are a trigger that
  resizes the map: `Reset_All_Subzones` (40% of the FREMNANT step; its `std::map` of staged connections is 15%
  of the step), `RadarClass::Reset_Radar` (24%) and `CellClass::Recalc_Attributes` (18%).
- ARELE frames 2,426 to 2,456 (12 to 23 ms) are soldiers whose searches without a zone corridor read about 6,800
  cells and fail; they are recorded on their second failure.
- FCAPSULE frame 1,598 (19 ms) and EHEAD frame 1,681 (12 ms) are death weapons that reach many structures.

In the long run of SHAND, frames 17,937 to 17,944 show logic steps of 0.9 to 5.1 seconds. These are not game
work: the hang reports written during them show 0 to 62 ms of processor time used in each stall of 5 seconds,
stopped at unrelated places. The process did not run.

### Open after this round

- The closure proof on SFATAL still asks about 5,000 steps a request a frame. The verdict of a step into a cell
  with a structure reads the mover's mission and targets and the state of what stands in the cell, so we found no
  key that says it cannot have changed.
- `MapClass::Nearby_Location` under `FootClass::Basic_Path`, 6.8% of the logic on SFATAL: the same three soldiers
  look for a free cell near a goal inside a structure every frame.
- The candidates of the ring scans, 21% of the logic late in FREMNANT, as in the rounds before.
- The map resize above; [the next round](#map-resizes-and-stranded-vehicles-december-2026) made its zone reset faster.

## Map resizes and stranded vehicles, December 2026

### Transports stuck behind a stranded tank

Late in ETOTAL on the hardest difficulty five computer LCRF transports stood two cells from their landing cells and
each made two path searches a frame that succeeded. The next cell held a tank of an ally that an earlier transport
had unloaded outside the playable area, where the tank finds no target and no path. A blocked unit nearer its goal
than `CloseEnough` (4.25 cells in Mental Omega) gives its destination up, and its team, which wants it within `Stray`
(2 cells), assigns the destination again on the next frame. gamemd does both.

gamemd never leaves the tank there. `UnitClass::Mission_Unload` (0x73D630) places a vehicle on the cell that
`MapClass::NearByLocation` finds (the call at 0x73DADD), which is always inside the playable area; we placed it on the
cell beside the transport. The unload now follows gamemd, with its rule of two free cells in a row.
`tests/autotest/transport-unload-map-edge.txt` covers it.

The log counts the searches made without a zone corridor, nearly all of which came from these transports:

| Frames | Before | After |
|---|---|---|
| 10,000 to 12,000 | 7,003 | 328 |
| 12,000 to 14,000 | 20,235 | 231 |
| 14,000 to 16,000 | 42,805 | 45, to frame 14,528 |

The battle differs from about frame 3,300 on, so logic times of the two builds are not comparable: the landings now
arrive, and a player who gives no orders loses at frame 14,528.

### The links of a map resize

A trigger that resizes the map rebuilds the subzone graph. The links between subzones were staged in a `std::map`.
They now go into a vector that is sorted once, with a stable sort that keeps the first staging of a pair, so the
graph lists its links in the same order. We ran each part of the resize 40 times in one step and took the fastest:

| `Reset_All_Subzones` | Before | After |
|---|---|---|
| EMIGDAL, frame 1,715 | 8.3 / 10.7 ms | 10.8 / 5.2 ms |
| FREMNANT, frame 1,710 | 31.3 ms | 12.3 / 13.4 ms |

The machine was under load, which the first EMIGDAL run after the change shows: the attribute step beside it, which
did not change, took 21.0 ms there and 8.5 to 11.9 ms in the other three. The `hash` lines (one every 100 frames) of
four runs each of EMIGDAL, FREMNANT and FCAPSULE are the same before and after.

The rest of the step is spread over `RadarClass::Reset_Radar`, `CellClass::Recalc_Attributes` and
`MapClass::In_Local_Radar`, with nothing above 16%.

### Open after this round

- The shroud growing back on SARCHE, the one Mental Omega mission of 97 with `ShroudGrow=yes`. Redrawing only the
  changed areas took the slowest frame from 150 to 163 ms down to 14 to 32 ms, but we left it out: areas around a
  light (`AlphaImage`) are already drawn with dark stripes early in that mission, and the full redraw at frame 900
  is what repairs them. That fault has to be fixed first.
- gamemd keeps a transport that finds no room unloading until there is some (0x73DC71); ours ends the unload.

## The opening of Soviet 23, December 2026

We looked for what costs time in the opening of Soviet 23: Fatal Impact (SFATAL): frames 1200 to 3200 on Hard
without input, at the furthest view a player reaches, 3840x2160, with `GpuVoxels=no`.

### The ground under a building redrawn every frame

A building under an Iron Curtain is redrawn every frame for its brightness pulse, and so is one an airstrike
attacks. Its picture is part of the tile layer, so each time the tiles, overlays, terrain objects and shadows of its
area were drawn again under it. SFATAL has two `YASPAT` under a long Iron Curtain in view, two areas of 188x187
pixels a frame, and that was most of `draw.terrain`.

`keptground.cpp` now keeps a copy of the colours and depths of such an area as they stand before the buildings are
drawn. When the same area comes up again and only pictures of buildings changed in it, the copy goes back into the
tile layer and only the buildings are drawn. A copy is made the second time an area comes up. It is dropped when
anything else is redrawn within reach of it: a cell, a dirty area registered for another reason, a strip that scrolls
in, or the whole view. It is not used while its light values, its depth base or its emissive mask differ from when it
was made, while a light step fades, or where two areas overlap, because shadows drawn twice are darker. A copy goes
after 64 passes without use, and all copies together hold at most 2 million pixels.

`OPENYR_KEPT_GROUND_CHECK=1`, or the `keptgroundcheck 1` step, draws the ground in full and compares it with the copy
at each use. It found no difference on SFATAL. `tests/autotest/kept-ground.txt` runs the check with scrolls, blasts, a building placed and
destroyed beside the pulsing ones and zoom changes, and then compares the window with one drawn afresh.

| SFATAL, frames 1200 to 3200, two runs each | Before | After |
|---|---|---|
| Pictures a second | 190 / 187 | 198 / 196 |
| `draw.terrain`, average | 0.57 / 0.57 ms | 0.35 / 0.35 ms |

What is left of `draw.terrain` is mostly page faults, covered under "Areas redrawn in every frame".

### The voxel loop

The slowest frames of the opening are 1804 to 1824: an army turns, and 60 to 140 hulls, turrets and barrels need a
new picture in each frame. The two drawers for lit layers took 18% of the samples of those frames. For every voxel
they read the transform and the table addresses from memory again, because the bytes they write may alias them, and
called `Emissive_Voxel_Highlight`.

`Draw_Lit_Layer` keeps the steps in locals, adds positions in 32 bits (only the low 16 count), and works out the
highlight of each shade row once a layer. It replaces both drawers. `Draw_Voxel_Shadow` keeps its steps in locals the
same way. The `voxeldraw` test holds the drawers to the recorded output as before, and now also to a plain loop over
400 random layers, with steps of either sign and with and without the highlight mask.

| SFATAL, frames 1200 to 3200, two runs each | Before | After |
|---|---|---|
| Pictures a second | 198 / 196 | 198 / 198 |
| `draw.voxels`, average | 0.37 / 0.39 ms | 0.32 / 0.32 ms |
| Slowest 1%, frames 1200 to 2200 | 10.5 / 11.8 ms | 10.1 / 10.4 ms |

## Areas redrawn in every frame, December 2026

Measured on the opening of Soviet 23: Fatal Impact (`SFATAL`), frames 1,200 to 3,200, Hard, no input, 3840x2160 at
the furthest zoom, in two rounds of old, new, new, old.

| | frames a second | ms a frame | draw ms | slowest 1% of frames, ms |
|---|---|---|---|---|
| before | 194 to 196 | 5.12 to 5.14 | 2.69 to 2.71 | 10.4 to 10.5 |
| after | 203 to 204 | 4.91 | 2.46 to 2.47 | 10.0 to 10.1 |

Two Spatha Defense Systems (`YASPAT`) stand under an Iron Curtain for the whole opening. A structure under the Iron
Curtain pulses, so `BuildingClass::AI` marks it in every frame and the background pass draws two areas of 188 by 187
pixels again each time: the depth values are wiped and the tiles, structures and terrain objects inside are drawn.
A sampling profile put 43% of a frame in the draw, and of the draw 6% in the depth wipe and 13% in the tiles, most
of it page faults. The write watch of the depth and alpha buffers was reset in every pass, and the first write to a
reset page is a fault of about 1,700 cycles.

The two buffers now use the steady write watch the frame surface has (`WriteWatch_Take` with `steady`), with two
changes for buffers that scroll ([GPU_MAP.md](GPU_MAP.md#uploads)). A pass that sends rows whole releases their
steady pages (`WriteWatch_Release`), so a page that is no longer written is not sent again, and the full reset
every 32 takes is left out. A take that lists more than a quarter of the pages, or more than 64 runs, resets all
pages in one call and turns none steady. A page turns steady after 16 takes in a row, not two: with two, pages
that are written for a few frames were each sent once more, and the opening of `EMIGDAL` uploaded 542 KB a frame
in place of 507 KB and ran 0.4% slower in three rounds. With 16 it uploads 514 KB and runs as fast as before.
While no page is steady or one take short of it, the take reads and resets the watch in one call, as before;
resetting the listed pages run by run cost `EMIGDAL` the same 0.4%. The depth
wipe fell to 0.4% of the draw.

The hash lines and the window pictures at frames 1,301, 1,810, 2,000, 2,001 and 2,500 equal the build before, and
the upload check finds no difference over the whole opening.

### Tried and left out

- Vehicles with more than eight turret pictures (`TurretCount`, 56 on `AMC`) render the
  turret in every draw, because the key of a rendered part has three bits for the turret. Keys for the other
  turrets took the uncached renders from three a frame to none and the vehicle phase from 0.39 to 0.34 ms, but the
  frame rate did not move in two rounds.
- The run loop of `IsometricTileTypeClass::Draw_Tile` with its pointers in locals: 1% (199 to 200 against 201 to
  202 frames a second in two rounds).

### Open after this round

- The redraw of the two areas still walks the whole ground layer for the structures in them (`Ground_Objects_In`).
- A structure under the Iron Curtain is marked in every frame, although its brightness only changes in the two
  pulse stages.
- Every soldier is filled into the render scene again in every frame (`RenderScene_Fill`, 4% of a frame), and
  `LayerClass::Sort` asks each object for its sort value twice (2%).
- The slowest frames of the opening are frames 1,804 to 1,827, after the trigger at frame 1,800 brings in a force:
  first renders of vehicle poses are 42% of their draw and the shroud its sight uncovers is 21% of their logic.
- The message list fills a background rectangle for each glyph (6% of the draw phase's own time).

## Object walks and the message list, December 2026

Measured on the opening of Unthinkable (`ETOTAL`) and on `SARCHE`, frames 1,400 to 4,000, and on an eight-player
match on `octagonymega`, frames 9,000 to 13,000, all with no input at 3840x2160 and the furthest zoom. Other work ran
on the machine, so frame times say little. We counted the game thread's cycles for each part of a frame
(`QueryThreadCycleTime`) and ran the old and the new code at the same moment, in 3 to 6 pairs (2 for the eight-player match). What the rest of the
machine does moves all parts of a frame alike, by 2 to 3% from pair to pair, so the figures are the change against
the game logic of the same run, which none of these steps touches. The error is the standard error over the pairs.

| Step | `ETOTAL` | `SARCHE` | Eight players |
|---|---|---|---|
| one sort value for each object, and the fill of out-of-view objects | -2.1% +/- 0.1 | -3.2% +/- 0.3 | |
| of these, the fill | -1.4% +/- 0.3 | | |
| loads ahead of the sort and of the draw walk | -0.9% +/- 0.2 | -2.8% +/- 0.1 | |
| messages left in place | -1.5% +/- 0.4 | -3.3% +/- 0.9 | |
| all of them | -4.5% +/- 0.3 | -8.6% +/- 0.9 | -2.9% +/- 0.2 |

### The walks over the object layers

`LayerClass::Sort` asked both objects of each neighbouring pair for their sort value, so each object was asked twice.
It now carries the value of the object it holds from one pair to the next. The order comes out the same. Most of the
time left in this loop, and in the walk of `Tactical::Draw_Objects`, was the wait for an object's memory: both read a
few values of thousands of objects that lie all over the heap. They now ask for the object six places ahead
(`prefetch.h`), as the logic loop has done for the next two.

### The render scene's fill

Soldiers and animations are filled into the render scene again after every game frame. A draw of one out of the
view reads its place and stops there. The fill therefore works out the place first and leaves the rest when the place
is out of view (`RenderItem::IsPlaceOnly`). When the view moves over the object before the next fill, the draw makes
the fill up. The render item check compares every value, so the fill is whole while it is on.

### The message list is left in place

A message at the top left of the map was printed in every frame. With the map drawn by the GPU the frame surface holds
the map layer key there, and each of those frames filled the rows of the text with the key, printed a rectangle and a
glyph for each letter, copied the rows to the window's surface and compared them with the last upload. On `SARCHE` this
was up to 14% of the profile's samples.

The list now stays on the surface (`heldmessages.cpp`). After printing it over nothing but the key, we keep a copy of
its pixels and a string of all that the picture depends on: the texts, places, styles and colours. While the string is
the same and the pixels still equal the copy, the key is filled in around the list and it is not printed. A typed
line, a full redraw or something else drawn there prints the list as before, and so does every 120th frame.

This is for the list that the code draws, at `MessageSize` 100, which Auto gives a 4K screen. At other sizes the list
is an interface document. `OPENYR_HELD_MESSAGES_CHECK=1`, or the `heldmessagescheck 1` step, prints the list over
itself in each frame that leaves it in place and logs any pixel that changes.

The hash lines of all three scenes equal the build before. So do window pictures at 14 frames of the two missions, at
rest and while the view moves, but for messages that ran out in one run and not in the other: a message stands for a
time by the clock, and two runs of the old build differ in the same way.

### Tried and left out

- `TechnoClass::Is_Radar_Visible` asking for the height last: no change on `ETOTAL` (0.1% +/- 0.2).
- Loads four objects ahead in the fill of the render scene: 0.1% +/- 0.1 on `ETOTAL`, nothing on `SARCHE`.
- Loads further ahead in the logic loop (five and three, or eight and four, objects in place of two and one): no
  change on `SARCHE` and no clear one on `ETOTAL`.
- Skipping the redraw of a structure under the Iron Curtain: its brightness does change in nearly every frame.

### Open after this round

- `MapClass::Nearby_Location` for a unit that cannot reach its target reads about 1,150 cells in every frame of
  `ETOTAL` (2%).
- The comparison of the frame surface with the last upload (`TileDiffClass::Compare`) and the write watch are each
  2 to 6% of a frame.

## The missions of Foehn Rising, December 2026

Foehn Rising is a mission pack for Mental Omega with a name for being heavy to run. We ran its 34 missions for 8,000
to 12,000 frames each with a script that starts their battles, at 3840x2160 and the furthest zoom, beside `ETOTAL`
measured in the same way. Other work ran on the machine, so times say little: the figures are cycles of the game
thread (`QueryThreadCycleTime`), and each change was measured with the old and the new build running at the same
moment. The hash lines of every pair are the same.

A frame of the heaviest thousand frames cost 18 to 1,613 million cycles in the 34 missions and 76 million in
`ETOTAL`; 18 missions were above `ETOTAL`. The two at the top, `EBURIAL3` and `FBURIAL3`, and `FMEDAL` for a while, were
heavy through our own limit on waves. The next ones, `FAPOCA`, `FAPOCA2`, `EBURIAL` and `SHOLY`, are heavy through what
the maps hold. `FAPOCA` and `FAPOCA2` have about 2,100 structures and 900 units, soldiers and aircraft.

| Step | Where | Before to after |
|---|---|---|
| more than eight waves of a picture | `EBURIAL3`, frames 1,500 to 5,600 | all work to 0.45, draw to 0.28 (one pair, with the walk and the failed corridors) |
| an atlas of 16 MB | `FBURIAL3`, frames 1,500 to 2,600 | all work to 0.860 +/- 0.002, draw to 0.757 +/- 0.007 (two pairs) |
| failed corridors, one walk | `FFATE`, frames 1,500 to 4,000 | logic to 0.987 +/- 0.001, draw to 0.967 +/- 0.001 (two pairs) |
| corridors of units that avoid threats | `EBURIAL3`, frames 1,500 to 3,200 | logic to 0.959 +/- 0.010 (two pairs) |
| the ground tile loop | a redraw of the whole view, `FAPOCA2` | 0.846 and 0.848 (two pairs of 40 redraws) |
| changed areas in a whole redraw | frame 3,544 of `FAPOCA`, 24,629 cells marked | 0.67 (one pair) |
| the palettes of a tint | one tint change, `FAPOCA2` | 0.620 and 0.624 (two pairs of 40 changes) |

All steps together, one pair a mission (two for `ETOTAL`), from frame 1,500 on:

| Mission, last frame | All work | Logic | Draw | Pictures over 420 million cycles of drawing |
|---|---|---|---|---|
| `EBURIAL3`, 5,600 (without the threat corridors) | 0.445 | 0.982 | 0.284 | |
| `FBURIAL3`, 5,200 | 0.916 | 0.980 | 0.856 | 37 to 9 |
| `FAPOCA2`, 5,200 | 0.921 | 0.977 | 0.882 | 20 to 18 |
| `FAPOCA`, 5,000 | 0.950 | 1.011 | 0.904 | 15 to 14 |
| `EBURIAL`, 3,000 | 0.982 | 1.005 | 0.948 | 4 to 4 |
| `ETOTAL`, 4,000 | 0.993 +/- 0.001 | 0.995 +/- 0.002 | 0.990 +/- 0.002 | |

A single pair is good to about 0.02. The slowest pictures of `FAPOCA` and `FAPOCA2` went from 9,300 and 9,517 to 2,834
and 2,567 million cycles, and the slowest logic step of `FAPOCA2`, the tint of frame 5,086, from 922 to 249.

### More than eight waves

A pass with more than eight sonic waves, magnetic beams, shockwaves and ring glows was composed in software, because
each takes a copy of the picture and there were eight views for them. `EBURIAL3` had 1,629 such passes in 8,000
frames and `FBURIAL3` 804. There are 128 views now ([GPU_MAP.md](GPU_MAP.md#limits)).

### Pictures past eight megabytes

These missions show so many different animations that the atlas of 8 MB filled in up to a thousand passes of a run.
In `FBURIAL3` 25 passes in a row then needed more than 8 MB of their own and were drawn in software (`arena size`). A
place in the index texture reaches the shader as a float, which holds every whole number only up to 16,777,216. The
atlas takes all of these places now. The pictures of a pass lie behind it and start at multiples of four, which a
float holds up to four times that.

### One walk of the ground objects

The background pass walked the ground layer once for the terrain objects and once for the structures of the redrawn
areas, and asked for the place of each picture again in every area. `Ground_Objects_In` finds both in one walk, loads
ahead, and keeps the places.

A pass that redraws the whole view also drew the marked cells' and dirty areas' structures, terrain objects,
overlays and shadows a second time. It now drops these areas first. The pictures are the same at 11 frames each of
`ETOTAL` and `FAPOCA`, but for the message list and the sidebar, which run by the clock.

### The ground tile loop

`IsometricTileTypeClass::Draw_Tile` was 47% of a redraw of the whole view. Its loop kept its cursors in a global
struct, so each pixel read and wrote them in memory. In the round on [areas redrawn in every
frame](#areas-redrawn-in-every-frame-december-2026) locals gained 1% of a frame, since few tiles are drawn then. A
depth test of eight pixels at a time gained 0.5% and 4.5% more in two pairs, within the noise, and we left it out.

### Corridors that were searched again

The slowest logic steps came when an attack began. A unit out of range goes through the places it could fire from and
asks `AStarClass::Test_Cell_Walk` for the way to each, up to two corridor searches for each of dozens of places. In
`EBURIAL3` 80% of a step of 3,800 million cycles went there. Two kinds of search were never remembered: those that
failed, and those of units that avoid threats. Both are now. The second kind also depends on the house's threat map,
so `HouseClass::Note_Threat_Change` gives the map a new number whenever a value in it may change, and the number is
part of the key. The search leaves out areas the unit cannot enter before it works out the threat of the step.

| Logic step, million cycles | Before | After |
|---|---|---|
| `EBURIAL3`, frame 2,730 | 3,719 / 3,808 | 972 / 956 |
| `EBURIAL3`, frame 2,736 | 2,332 / 2,228 | 955 / 1,005 |
| `EBURIAL3`, frame 3,074 | 1,734 / 1,857 | 495 / 524 |
| `FFATE`, frame 1,444 (failed searches) | 1,335 / 1,444 | 498 / 539 |

With `OPENYR_ASTAR_CHECK=1` the real search ran beside 105,000 remembered corridors of `EBURIAL3`, with threats and
without, and 115,000 before that without them: no difference.

### The palettes of a map tint

Maps change the light with Retint Red, Green and Blue in a row in one trigger, 66 times in this pack. Each built every
palette again and marked the whole view. Only the last of such a row does so now
(`tests/autotest/retint-three-actions.txt`), and `Adjust_Color` works on eight colours at a time.

### Open after this round

- An order that sends a large force to one far goal. At frame 2,834 of `EBURIAL` about 170 units each searched some
  25,000 cells, 8,000 million cycles in one step. No corridor leads to that goal although the way exists, so every
  unit falls back to the search of the whole map, as in the original game. The searches succeed and start in
  different places, so nothing can be shared without changing paths. [`ParallelPaths`](#parallel-path-searches)
  spreads them over threads, at the price of a rule that changes paths.
- A redraw of the whole view is still the slowest picture: 1,700 to 2,800 million cycles, for a reveal, a tint or a
  jump of the camera. Drawing the tile layer on the graphics card ([GPU_DRAW_ALL.md](GPU_DRAW_ALL.md)) removes most of
  a reveal or a jump, but not of a tint: with `GpuTerrain=yes` a tint cost the same as
  without in two runs each, since the layer is dropped when a palette table changes before its draws are taken. Both
  runs also had 30 passes refused with `submit failed` before frame 600, whose cause we have not looked for.
- The target scans of about 2,000 structures, 44% of the logic of `FAPOCA`.

## The classic interface on the graphics card, December 2026

With `GpuRender=yes`, the default, the graphics card drew the map view in the modern interface only. It now draws it in
the classic interface too ([GPU_MAP.md](GPU_MAP.md)). We compared the classic interface with `GpuRender=no`, which draws
as the classic interface always did before, the classic interface with `GpuRender=yes`, and the modern one, in turn, for
three rounds at 3840x2160 with `VSync=no` and `FrameRateLimit=0` over game frames 3,500 to 4,300. Other builds and games
ran on the PC, so compare the columns and not the times themselves. The numbers are means of the three rounds.

| ms a frame | Classic, software | Classic, graphics card | Modern |
|---|---|---|---|
| ETOTAL (`ZoomOutView=4K`, furthest zoom), whole frame | 69.3 | 12.6 | 10.6 |
| ETOTAL, `draw.objects` | 33.6 | 3.8 | 3.2 |
| ETOTAL, `draw.tilecopy` | 9.1 | 0.0 | 0.0 |
| ETOTAL, `present.upload` | 15.7 | 1.5 | 1.2 |
| Skirmish on XMP29U2 with one computer player, whole frame | 11.5 | 1.5 | 1.9 |

The `hash` lines, every 100 frames, were the same in all three.

## Large missions, second round, December 2026

The points that the round on Foehn Rising left open, with the same missions, 3840x2160 and the furthest zoom. Other
work ran on the machine, so the figures are cycles of the game thread, and the old and the new build ran at the same
moment. Work that helper threads take over is not in these cycles; where that matters we give the time as well. The
hash lines of every pair are the same.

All steps together, two pairs a mission and one of `FBURIAL3`, new against old:

| Mission, frames | All work | Logic | Draw |
|---|---|---|---|
| `EBURIAL`, 1,500 to 3,300 | 0.945 +/- 0.006 | 0.938 +/- 0.007 | 0.944 +/- 0.003 |
| `EBURIAL3`, 1,500 to 4,300 | 0.980 +/- 0.004 | 0.991 +/- 0.003 | 0.966 +/- 0.005 |
| `FBURIAL3`, 1,500 to 4,300 | 0.976 | 1.000 | 0.956 |
| `FAPOCA2`, 1,500 to 4,300 | 0.982 +/- 0.013 | 1.006 +/- 0.010 | 0.963 +/- 0.014 |
| `ETOTAL`, 1,500 to 4,000 | 0.962 +/- 0.027 | 0.985 +/- 0.019 | 0.940 +/- 0.031 |

The two pairs of `ETOTAL` and of `FAPOCA2` lie far apart, so their logic figures show no change either way.

### Redraws of the whole view

A redraw of the whole view is asked for where the whole view changes: by a tint of the map, the light of a storm, a
reveal, a shroud or a gap generator that is lost, and a jump of the camera. No part of it can be left out, so it was
made faster:

- The tiles of a full redraw are collected first (`Collect_Lit_Tiles`) and drawn in bands of rows on up to four threads
  (`Draw_In_Row_Bands`, `rowbands.h`). Each thread draws its rows of all tiles in their order, so each row comes out as
  before. Whatever draws over a tile, such as a crater, calls `Draw_Collected_Tiles` first. Fewer than 1,000 tiles are
  drawn on the game thread.
- The lit pixels of a tile, a sprite row with a depth shape and the shroud's rows are drawn eight at a time
  (`pixelruns.h`). `tests/pixelruns` compares each with its loop of single pixels.
- The depth and alpha buffers are filled, and their upload is copied, in bands too.

Whole redraws by 40 tints in a row, the median of each run, one game at a time, old and new in turn. "Draw" is the time
that passed, with the threads; the cycles are the game thread's.

| Mission | Draw, old | Draw, new | Cycles, old | Cycles, new |
|---|---|---|---|---|
| `FAPOCA2` | 747 and 709 ms | 587 and 600 ms | 2,602 and 2,587 million | 1,863 and 1,920 million |
| `EBURIAL` | 503 and 488 ms | 286 and 307 ms | 1,712 and 1,671 million | 998 and 1,002 million |

The PC was busy, so the times are long; the ratios are what counts.

`tests/autotest/whole-redraw.txt` records the pictures of tints, camera jumps and a reveal over craters.

### Searches of the whole map

At frame 2,834 of `EBURIAL` about 170 units each search some 25,000 cells. The time goes to waiting for the memory of
the cells. A search without a corridor looked up the zone of every neighbour and used it for nothing; it no longer
does. It also asks for the neighbours of the best node in the queue one turn ahead, since that node is most often the
next. Timed in one process, 260 searches with 6.6 million expanded cells took 1,527 cycles a cell before, 1,426 without
the lookup, 1,317 with the loads and 1,184 with both. The frame went from 7,422 and 7,040 to 5,455 and 5,974 million
cycles.

### Pictures of vehicle bodies

A body that no cache key names, such as a tilted vehicle or one with a turret animation, was rendered in every picture.
One vehicle type of `EBURIAL3` took 1.5 million cycles a frame in this way. Its picture is now
[kept](#kept-pictures-of-uncached-voxel-types) like that of a type with `DisableVoxelCache=yes`, also when it is a part
of a composed vehicle. The kept pictures have a store of their own, 32 MB, apart from the store of the keyed pictures.

The store of keyed pictures stays at 32 MB. A key names a facing within a step, and the picture kept under it is the
one that was rendered first. With 96 MB the store did not empty when it did before, so some vehicles showed another
first picture: every picture of `EBURIAL3` differed from frame 2,354 on, where 32 MB are full, and 23 of the first
2,500 pictures of `FBURIAL3`, by 12 to 27 pixels in those we looked at. Neither picture is more right, but work on
speed should not change one. The larger store did save two pictures of 250 to 410 million cycles in 2,800 frames of
`EBURIAL3`, in which the vehicles in view were rendered again. A full store now shows as `voxels full` in the [slow
sample log](GPU_DRAW_ALL.md#the-slow-sample-log).

### Map pictures that the graphics card refused

With `GpuTerrain=yes` the tile layer draws through a colour table for each light colour in view, 53 rows of 256 entries
each. The tables lay below each other in one texture, which can be 16,384 rows high. `FBURIAL3` needed 20,566 rows at
frame 61: the pass was refused with `submit failed`, the picture was drawn in software, and the next frame took 3,100
million cycles against 160 million without the refusal. A stock map with six lamps of far-reaching coloured light needs
47,000. There one pass was refused, and every second one while the software draws the layer too (`layerkeep 1`). The
texture now holds 16 rows beside each other, and neither place has a refused pass. We take this for the cause of the 30
refused passes of the last round too, but did not see those again. A refused pass now names the store
that could not take its data (`GPU_DIFF the ... do not fit their texture`). `tests/autotest/gpu-many-light-colours.txt`
shows such a view.

### Saves in parts

A match saves itself on a timer and when an objective is met, and a replay takes a snapshot every 2,700 frames. Each
stopped the game until the whole save was made. `Collect_Save` has up to five threads collect it in parts while the
game waits, the map's cells in several. Each part numbers its pointers for itself. `CollectedSave::Finish` joins the
parts and puts in the numbers of the whole save on the thread that packs or writes the file.

Six saves of one frame of `FBURIAL3`, 54 MB each: 90 to 163 ms in one pass, 34 to 50 ms of waiting in parts, and 29 to
54 ms on the other thread. In a stock skirmish with eight players at frame 5,000 it is 27 to 76 ms in one pass and 14 to
25 ms in parts, and in Mental Omega 43 to 61 ms and 21 to 34 ms, with one wait of 82 ms. The parts need free processors:
on a PC with some thirty other busy programs 30 more saves waited 7 to 121 ms, half of them under 22 ms, and one save of
the first series waited 3.8 seconds, which did not come again.

Since Beta 38 a replay collects its snapshot in slices between the draws of one frame ([REPLAYS.md](REPLAYS.md#going-back)),
and the timed saves of missions and skirmishes are collected in parts and written by another thread as well. A match that is
played is still collected in one go: a click between two slices would change the selection or the building being placed.
Six timed saves of a skirmish with eight computer players between frames 3,000 and 8,000 held the game for 50 to 79 ms before,
with the packing and the writing, and in two runs for 11 to 35 ms now. In Mental Omega it was 84 to 123 ms, and now 17 to
34 ms, or 40 to 100 ms in a run beside many other programs. Of 240 more states collected in parts at normal priority the
longest took 123 ms. What made the one save wait 3.8 seconds is not known. Our tests usually run at the lowest priority, where
other programs can keep a helper thread from its part until Windows gives it a turn, which it does after some four seconds.

The bytes are those of a save made in one pass. The `saveparts` autotest step compares them
(`tests/autotest/save-parts.txt`), and `tests/saveparts` holds the numbering. A save that the player asks for is still
made in one pass, since the game waits for it anyway.

### What was compared

- The pictures of every draw with `GpuRender=no` and `RenderFrameRate=0` (`drawdigest 2`): 2,500 of `EBURIAL3`, 2,000 of
  `ETOTAL` and 3,300 of `FAPOCA2` are the same. `FBURIAL3` draws some of its 2,500 pictures differently in two runs of the
  old build too; outside of those runs of frames the new build shows the old picture.
- The hash lines of skirmishes with eight computer players in both games over 12,000 frames, and of the missions above.

### Tried and left out

- Keeping the ground steps of the units of one search order from one search to the next: 1,569 cycles a cell against
  1,416. A heap that moves its nodes less often: 1,435.
- Loads for the object loop three and two, or five and three turns ahead instead of two and one: 1.011 and 1.013 of the
  logic.

### Open after this round

- The frame of 170 searches still takes some 5,500 million cycles. [`ParallelPaths`](#parallel-path-searches) spreads
  it over threads but changes paths, so it stays off.
- The target scans of `FAPOCA` and `FFATE` have no single slow place left: the slowest line takes less than 1% of the
  logic of `FAPOCA2`. A gain would need fewer candidates.

## Build variants

We measured four other ways to build the Release game against the plain 32-bit Release of the same source
(2026-12-04): link-time optimisation, profile-guided optimisation, the 64-bit build, and the 64-bit build with
profile-guided optimisation. [BUILDING.md](BUILDING.md#whole-program-and-profile-guided-builds) has the options. All
five keep `/O2 /arch:SSE2 /fp:precise`, and each logged the game thread's rounding mode at frame 0 as toward zero.
Since these measurements the 64-bit build is the only one we build
([BUILDING.md](BUILDING.md#why-the-build-is-64-bit-only)), and it compiles with `/O2 /fp:precise`.

Each run is a mission with no input at 3840x2160 with `ZoomOutView=4K` and `zoom 0.1`, which is a 3840x2160 map view,
with `GpuRender=yes`, no frame limit and one draw for each game frame. The Mental Omega missions run to frame 6,000
and are timed from frame 1,400; the Gedo Edition co-op maps run to frame 4,000 and are timed from frame 1,500. The
state hash is logged every 30 frames of the whole run. The builds ran in turn, in a different order in each of three
rounds, with no other game running. The table gives the mean of the rounds; a run that another game overlapped is left
out, which leaves two runs in the rows marked with an asterisk. The rounds agree within 3%, except the plain build's
first Unthinkable runs, which were 5% and 8% under its later ones. Game frames a second, then game logic and drawing
in ms a frame:

| Scene | Plain 32-bit | Link-time | Profile-guided | 64-bit | 64-bit profile-guided |
|---|---|---|---|---|---|
| Mental Omega Epsilon 22 "Unthinkable" (ETOTAL), `GpuVoxels=yes` | 166.5; 2.73, 3.10 | 170.6 (+2%); 2.62, 3.05 | 200.7 (+21%); 2.05, 2.78 | 194.4 (+17%); 2.35, 2.61 | 218.3 (+31%); 1.70, 2.72 |
| The same, `GpuVoxels=no` | 148.6; 2.78, 3.75 | 154.6* (+4%); 2.89, 3.70 | 172.5* (+16%); 2.03, 3.63 | 199.6* (+34%); 2.28, 2.52 | 234.2* (+58%); 1.74, 2.38 |
| Mental Omega Epsilon 24 (EMIGDAL) | 42.6; 9.02, 21.71 | 43.0 (+1%); 9.21, 22.54 | 45.8* (+7%); 7.21, 22.08 | 64.4 (+51%); 7.24, 10.21 | 68.7 (+61%); 6.13, 10.20 |
| Gedo coop_awither | 200.2; 2.98, 1.75 | 209.5 (+5%); 2.87, 1.67 | 245.7 (+23%); 2.30, 1.62 | 230.1 (+15%); 2.62, 1.48 | 278.4 (+39%); 1.98, 1.47 |
| Gedo DYZ | 180.9; 3.33, 1.91 | 188.9 (+4%); 3.20, 1.82 | 225.4 (+25%); 2.57, 1.71 | 208.2 (+15%); 2.93, 1.60 | 254.9 (+41%); 2.16, 1.61 |
| Gedo coop_paradoxPVP | 67.4; 9.65, 4.64 | 72.2 (+7%); 8.88, 4.47 | 85.1 (+26%); 7.15, 4.23 | 75.2 (+12%); 8.87, 3.92 | 91.2 (+35%); 6.62, 3.98 |

What each variant does:

- Link-time optimisation alone gains 1 to 7% in frame rate. Its hash lines equal the plain build's in every run.
- Profile-guided optimisation takes a quarter off game logic (20 to 27%) and 3 to 10% off drawing where the
  processor does the drawing; on EMIGDAL, where the GPU map pass is three quarters of a draw, drawing does not change.
  Its hash lines equal the plain build's in every run, including the four scenes the profile was not recorded on. The
  profile was recorded on Unthinkable to frame 3,000 with `GpuVoxels` on and off, the stock large battle
  (`bench-large-battle.txt`) and Gedo coop_paradox to frame 2,500, which takes about 17 minutes with the instrumented
  build. The link compiles the fifth of the functions that the profile saw run for speed and the rest for size, and
  `OpenYRGame.exe` shrinks from 19.0 MB to 13.5 MB, so a scene unlike the training set runs code that was optimised less.
- The 64-bit build takes 8 to 20% off game logic and about 15% off drawing. Drawing gains most where it does
  64-bit integer work: the software voxel drawing of `GpuVoxels=no` (1.04 to 0.32 ms a draw) and the GPU map pass on
  EMIGDAL (16.2 to 6.0 ms a draw).
- Both together add up: 31 to 61% more frames a second.

The 64-bit build does not play the same game as the 32-bit build. Each repeats its own hash lines in every run, and the two agree on coop_awither and DYZ to frame 4,000, but their hashes part on Unthinkable at frame 5,556, on EMIGDAL between frames 4,651 and 4,680, and on coop_paradoxPVP between frames 1,861 and 1,890. [BUILDING.md](BUILDING.md#why-the-build-is-64-bit-only) gives the cause, which we have not narrowed to one function, and what follows for network games, replays, saves and movies.

## The classic interface on the graphics card, December 2026

With `GpuRender=yes`, the default, the graphics card drew the map view in the modern interface only. It now draws it in
the classic interface too ([GPU_MAP.md](GPU_MAP.md)). We compared the classic interface with `GpuRender=no`, which draws
as the classic interface always did before, the classic interface with `GpuRender=yes`, and the modern one, in turn, for
three rounds at 3840x2160 with `VSync=no` and `FrameRateLimit=0` over game frames 3,500 to 4,300. Other builds and games
ran on the PC, so compare the columns and not the times themselves. The numbers are means of the three rounds.

| ms a frame | Classic, software | Classic, graphics card | Modern |
|---|---|---|---|
| ETOTAL (`ZoomOutView=4K`, furthest zoom), whole frame | 69.3 | 12.6 | 10.6 |
| ETOTAL, `draw.objects` | 33.6 | 3.8 | 3.2 |
| ETOTAL, `draw.tilecopy` | 9.1 | 0.0 | 0.0 |
| ETOTAL, `present.upload` | 15.7 | 1.5 | 1.2 |
| Skirmish on XMP29U2 with one computer player, whole frame | 11.5 | 1.5 | 1.9 |

The `hash` lines, every 100 frames, were the same in all three.

## Freezes on a busy PC, December 2026

Test runs beside many compilers and other games reported a main thread that stood still for five seconds or more. We
read 97 reports of 30 and 31 December. 35 come from tests that stall the thread on purpose. Of the other 62:

| What the main thread did | Reports |
|---|---:|
| File call, mostly a write to our log, in many games in the same seconds | 31 |
| Wait for the lock of the process heap, in one of our allocations | 13 |
| Wait or stop inside the graphics driver | 5 |
| Another wait without processor time | 5 |
| Ordinary code, without processor time | 4 |
| Ordinary code, with processor time | 2 |
| Report without the data to tell | 2 |

The heap lock is a priority inversion. The NVIDIA driver has 14 to 34 threads of idle priority in our process, and they
allocate from the process heap, as our C runtime does. While threads of higher priority keep every processor busy, Windows
gives an idle thread no time for four to five seconds. If it holds the heap's lock just then, the main thread waits as long.
The reports of that time did not name the holder. In the eight whose minidump we could match, idle threads were using the
heap or waiting for it, so that a driver thread was the holder is likely but not proved.

A small program has the same threads without a game: a main thread that allocates every 16 ms at below normal priority, six
threads of idle priority that allocate all the time, and 20 busy threads of an idle process, as our compilers are. Six
runs of 12 seconds each, in turn:

| | Runs with a wait over 1 s | Longest wait of each run, ms |
|---|---:|---|
| Threads left alone | 5 of 6 | 13, 4677, 4714, 4725, 10732, 15149 |
| Threads raised after 150 ms | 0 of 6 | 62, 225, 251, 251, 253, 267 |

So the hang watchdog raises the process's threads of low priority to normal once the main thread has stood still for
150 ms, and puts them back at its next beat (`threadlift.h`).

We did not get the freeze to come back in the game itself often enough to compare the two there. In 13 runs with the
threads left alone and 15 with them raised, with 6 or 20 idle threads of ours that allocate and 18 or 20 busy threads
beside the game, no run had a wait over 1 s.

In a large battle at 1920x1080 without a frame limit, five runs each, a frame took 1.01 to 1.16 ms (mean 1.06) with the
threads left alone and 1.05 to 1.14 ms (mean 1.09) with the watchdog allowed to raise them. The difference is within the
spread of the runs. All ten runs ended in the same game state.

A heap of our own for the C runtime did not end the freezes, and we dropped it. The driver also allocates from the process
heap on the main thread, inside our draw calls, and three reports of a game with a separate heap were such waits. In
those games we ran three idle threads of our own that allocate, to stand in for the driver's.

Raising the threads does not help when the main thread itself gets no processor, when a thread at normal priority
gets none, or when the disk is slow. With a program of normal priority on two processors and the game started on those
two, the main thread waited up to 5.9 s for a driver thread that is not of low priority, and up to 5.6 s with the others
raised. `stall.txt` tells the first case and the load of the PC; see the crash reports page of the manual.
