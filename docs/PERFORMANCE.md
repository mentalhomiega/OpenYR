# Performance timing

`[Options] PerfLog=yes` in `RA2MD.INI`, or the `perflog 1` autotest step, makes the game write
timing and count lines to the debug log once a second. They show where a game frame, a draw and a
present spend their time. The [performance overlay](#performance-overlay) shows the same timings on
screen. The code is in `code/perfstat.h` and `code/perfstat.cpp`.

The measurements further down name `SoftShadows`, `Bloom`, `Shockwaves` and `CloudShadows`. We removed those GPU effects on 2026-11-20 ([GPU_MAP.md](GPU_MAP.md#settings)), so the keys no longer exist. The runs stay as the record of their time.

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

- The `PerfOverlay` command cycles it through Basic, Detailed and off. Its default key is Ctrl+Shift+P
  in both control schemes, and the keyboard page rebinds it like any other command.
- `PerfOverlay=Off|Basic|Detailed` under `[Video]` sets the level at start. The Graphics page shows it as
  the Performance overlay switch, which picks Basic. The key changes the same setting, so the next save
  of the settings keeps the level the key left.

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
| `voxel hit`, `voxel miss` | Cache-eligible voxel draws found in or missing from the cache, when the draw is not between game frames |
| `voxel smooth hit`, `voxel smooth miss` | The same, for draws between game frames, where the facing is blended toward the previous frame's |
| `voxel uncached` | Voxel draws that do not use the cache: aircraft bodies, a body with no cacheable pose (for example tilting), a turret part while its recoil is under way, and types with `DisableVoxelCache=yes` |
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
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/perf_bench.ps1 -Build agent14 -Runs 3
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

- `tests/autotest/bench-bigmap-crossing.txt` puts two armies of 90 vehicles and 90 infantry about 200 cells apart on XMP22S8 and sends them across the map for 7200 frames. Run it with `scripts/perf_bench.ps1 -Build agent27 -Script src-agent27/tests/autotest/bench-bigmap-crossing.txt -Map XMP22S8.MAP -AIPlayers 1`.
- `tests/autotest/bench-mission-all02.txt` plays Yuri's Revenge Allied 2 with a 240-unit army. Add `-Map ALL02UMD.MAP -Campaign`.

On the big-map crossing, `frame.pathfind` is 68% of `frame.logic` (about 2.3 of 3.5 ms). A search spends about 22% in the hierarchical zone search and 78% in the cell search; `Can_Enter_Cell` is about 35% of the whole search. Retries and searches without the zone corridor are under 0.2% of searches there; in ALL02 most cell searches fail and retry. The worst frames (about 110 to 140 ms in both benchmarks) are one frame with 255 to 270 searches, started when a group is ordered across the map. No single search takes more than 3.4 ms.

## Path search speed-ups

Two changes leave every path as it was.

- **Corridor cache.** A first-try zone search for a unit that does not avoid threats depends only on its start and goal zones on the three levels, its movement zone and the zone graph. `AStarClass::Find_Path_Hierarchical` keeps the result of such a search in a 1,024-slot table and, on a repeat, writes the same path lists, counts and corridor stamps without searching. Retries (banned edges), failures and threat-avoiding units are never cached. Every function that changes the zone graph calls `Search.Invalidate_Hierarchical_Cache`; so do `AStarClass::Reset` and `Update_Map_Dimensions`. On the big-map crossing 88% of lookups hit.
- **Prefetch.** When the cell search expands a node, it starts the cache misses for the eight neighbours' cells, zone entries and visit stamps together before it reads them.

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

A request is the start cell, the goal cell, the mover's type, whether it is on a bridge, locked, allowed to leave the map or tethered, and the scenario-init flag. Only requests that are certain to depend on nothing else are kept: units and infantry that are not trains, tunnellers, restricted to a land type or threat-avoiding, searched with `max_loops` -1, no zone override and `AVOIDANCE_NONE`, on the main pathfinder (the worker pathfinders of `ParallelPaths` keep nothing). A request that fails once is noted; when it fails a second time, that search runs with a recorder beside it, and the record is kept in a 256-slot table (`code/pathfail.h`, `PathFailCache`). Records are dropped when the zone graph changes (`Invalidate_Hierarchical_Cache`, which every zone rebuild already calls).

A record holds up to two proofs that the search would fail again, and the request is skipped when either holds.

- **Closure.** After the failed search, `Compute_Fail_Closure` floods every cell and bridge level the cell search could ever reach from the start, taking every step the mover may take and ignoring the zone corridor, step costs and the search's limits. If the flood reaches the goal, or reaches a blocked goal from a cell the search would stop beside, the request has no closure proof. Otherwise the proof is the list of steps the flood was refused. Only a step that was refused can open the way, so the proof holds while every such step is still refused. A step into a cell that held nothing and had no reservation was refused by the terrain; it is tested again only when something now stands in the cell, and otherwise holds while the terrain of the cells the flood read is unchanged. A step into an occupied, reserved, walled or crate cell is asked of the mover's cell entry test again each time. The proof is dropped when a flood exceeds 150,000 states or 60,000 refused steps.
- **Exact replay.** The recorder notes every cell the search read, as a signature of what the verdicts read of the terrain (heights, ramp, bridge flags, tunnel, passability, whether the ground is closed to the mover's speed type, a wall or crate overlay), whether it was occupied or reserved, and, for the cells the zone corridor skipped, whether objects stand beside it. It also notes the verdict and step cost of every occupied cell. The proof holds while every signature, occupancy flag and adjacency answer is the same and every noted verdict and cost comes out the same. It is dropped when more than 20,000 cells were read.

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

| Game | Where the value comes from |
|---|---|
| Campaign or skirmish started from the menus | `ParallelPaths` in `[Options]` of `RA2MD.INI` |
| Any game started from a launch file | `ParallelPaths` in `[Settings]` of the launch file |
| Multiplayer started from the menus | Always off for now |
| Saved game | The value the game was started with |

`PathThreads` in `[Options]` of `RA2MD.INI` is the number of threads on this machine, 1 to 32. The default 0 uses one less than the number of processor threads, at most 8. The thread count does not change any path, so players in one match can use different counts.

Both `RA2MD.INI` keys have a row on the Performance settings page: Parallel path searches and Path search threads.

A frame makes two batches:

- **Before the units move.** Each walking or driving unit that will ask for a path in its turn gets that path searched from the map as it stands at the start of the frame. The unit takes the path when it asks with the same start, goal and avoidance.
- **After the units move.** A unit that asks for a path with none made for it stops its movement step and goes on a list. The list is searched after the last unit's turn, and each listed unit then repeats its movement step in list order. It starts moving in the same frame; only its place in the frame's order changes.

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
- The clock is `std::chrono::steady_clock`. On Windows it is the performance counter.
- Only the phases listed above are timed. Work outside them is not in any phase. To find it, subtract
  the child phases from their parent; `draw.total` also covers the screen copy before the present.

## Texture updates

The presenter keeps a copy of what each texture holds and compares the next picture with it in tiles of
32 by 16 pixels. It sends the tiles that differ, as rectangles, and sends nothing when no tile differs.
The frame, the map layer under it and the emissive masks all go this way. A texture that was just created
is sent whole, and so is a picture of which half or more has changed. `uploadverify 1` in an autotest
script checks every update against the picture and `uploadverify 0` writes the counts of checks and
mismatches.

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

The map's two surfaces and its depth and alpha buffers are made once, at load, for the largest map view the player's zoom allows on that screen. By default that view is 2560x1440 map pixels, since `ZoomOutView` ([manual](../manual/content/keys/zoomoutview--client-settings.md)) limits the zoom out to what the original game shows at 2560x1440; `ZoomOutView=4K` makes it 3840x2160, and Debug mode in a single-player game lifts the limit to the range of 0.5. A scripted scene that zooms past the limit makes the surfaces again at its size. Each later change of the zoom uses part of
them: the tile layer, the depth buffer and the alpha buffer keep their contents where they are in memory,
and only the place where the view starts moves, as a scroll moves it. The part of the picture both views
show, with its emissive and shadow planes, is therefore neither copied nor sent to the GPU again; while the
GPU reads the tile layer in place, only the new edges of the three go up. The surfaces and buffers are made
again when the screen's map area changes size or place, and when the largest view grows past them, since
the zoom range follows the map's visible area. When the zoom returns to 1, the map surfaces are kept unused for the next zoom out, and
the depth and alpha buffers keep their size, until the screen's map area changes. The picture is drawn whole,
in the same buffers, while a light fade is deferred and with `OPENYR_NO_ZOOM_KEEP=1` in the environment.

Memory the map surfaces and the depth and alpha buffers use once the zoom has changed, as the `Map view` and
`Map surfaces` lines of the log give it. Before this change the same amount was used at the furthest zoom,
and less at a nearer one. Each emissive plane, kept while Enhanced HDR highlights need it, adds one byte for each pixel
of its surface's size.

| Screen, map | Largest view | Map surfaces | Depth and alpha | All |
|---|---|---|---|---|
| 1920x1080, XMP22S8 | 3840x2160 | 50 MB | 33 MB | 83 MB |
| 3840x2160, XMP04T8 | 7546x4245 | 199 MB, made for 7680x4320 | 128 MB | 327 MB |

These rows are the sizes at the furthest zoom before the zoom-out limit, which is what `DebugMode=yes` still gives. With the limit, the four buffers the first zoom change makes take these amounts (the `Map view` line of the log):

| Screen | Furthest zoom | Largest view | Buffers made | Before the limit |
|---|---|---|---|---|
| 1920x1080 | 0.75 | 2560x1440 | 37 MB | 83 MB |
| 2560x1440 | 1.0 | 2560x1440 | none | 147 MB |
| 3840x2160, scale 1 | none | 3840x2160 | none | 320 MB |
| 3840x2160, scale 2 (automatic) | 0.75 | 2560x1440 | 37 MB | 320 MB |

The tile layer takes two thirds of the map surfaces' share, because its memory holds twice its largest
picture for scrolling ([GPU_MAP.md](GPU_MAP.md#uploads)). At 3840x2160 the map surfaces were made at the
first zoom change of the game, when the largest view was 7680x4320, and were large enough for every later view.

The settled picture is the one a full redraw gives. `tests/autotest/zoom-glide.txt` glides ten mouse-wheel
steps out and ten back in on XMP22S8. Its `mapbuffers` lines show that the glide out changed the drawn zoom
five times and that only the first change made buffers. It logs the map digest of the settled view as left
and after a full redraw with `drawdigest 2`, which leaves out draws that repeat a frame's picture. The
number of draws in a game frame depends on the clock, so with every draw logged two runs gave different
frame and draw numbers for the same hashes; five runs now give the same log. At 1920x1080, window shots
taken during both glides and after them matched pixel for pixel the shots of a run with
`OPENYR_NO_ZOOM_KEEP=1`, in software and GPU drawing, and in GPU drawing also with `SoftShadows`, `Bloom`
and Enhanced HDR highlights on; the shots after the glides also matched with `RenderThread=yes`. The shots
after the glides matched those of the build before this change at 1920x1080 on XMP22S8 and at 3840x2160 on
XMP04T8.

Each step of the glide out, before and after, from one run each with the GPU busy with another program, so
the times are those of the processor only. Time is the zoom change itself in software drawing (making or
reusing the surfaces and buffers and moving the kept picture), as the `Map view` line gives it; drawing the
new edges is the same as before. Sent is what the GPU map pass sent of its textures in the passes that
followed the step, in GPU drawing.

| Screen, map | Step view | Made before | after | Time before | after | Sent before | after |
|---|---|---|---|---|---|---|---|
| 1920x1080, XMP22S8 | 2133x1200 | 4 buffers, 26 MB | 4 buffers, 83 MB | 6.2 ms | 13.5 ms | 27 MB | 91 MB |
| | 2400x1350 | 4, 32 MB | none | 8.5 ms | 0.3 ms | 33 MB | 5.1 MB |
| | 2742x1542 | 4, 42 MB | none | 10.8 ms | 0.4 ms | 43 MB | 6.9 MB |
| | 3200x1800 | 4, 58 MB | none | 15.3 ms | 0.5 ms | 59 MB | 9.9 MB |
| | 3840x2160 | 4, 83 MB | none | 19.7 ms | 0.8 ms | 84 MB | 15.7 MB |
| 3840x2160, XMP04T8 | 4266x2400 | 4, 102 MB | 2 buffers, 128 MB | 27.4 ms | 39.3 ms | 103 MB | 133 MB |
| | 4800x2700 | 4, 130 MB | none | 35.4 ms | 1.0 ms | 130 MB | 17 MB |
| | 5485x3085 | 4, 169 MB | none | 43.6 ms | 1.4 ms | 170 MB | 24 MB |
| | 6400x3600 | 4, 230 MB | none | 57.5 ms | 2.1 ms | 231 MB | 37 MB |
| | 7546x4245 | 4, 320 MB | none | 86.2 ms | 2.9 ms | 321 MB | 55 MB |

What is sent after a step is now the edges of the tile layer and of the depth and alpha buffers. A rectangle
that was named twice, as the strips a step brings in are by both the buffers and the background pass, goes
up once. The first step sends the whole of the new tile layer and buffers.

Some costs remain. In software drawing the presenter sends the whole map picture with every present, zoomed or not.
At 3840x2160 on XMP04T8 the view shot as the glide out left it differs from a run with `OPENYR_NO_ZOOM_KEEP=1` in 57
pixels, and the settled view after the glide in differs in 66 pixels even when it is redrawn whole; the build before this
change shows the same pictures as this one, and the cause is not yet known.

### GPU textures at a zoom step

A step used to make about ten GPU textures again when the drawn view changed size: the scene target, its depth
attachment, the post target, the readback, the snapshot, the two soft shadow masks, the tile shadow plane, the emissive
mask and the two glow pictures. In a ten-notch glide out at 3840x2160 that was 90 textures and 830 MB made, on ETOTAL with
`ZoomOutView=4K` and `InterfaceScale=2`. The first step also made the stores of the map surfaces and sent them whole, which
took about 42 ms to present and 35 ms to draw.

Now a texture is made when a pass first uses it. The shadow mask of `ShadowStacking=no` is made for the largest view the
zoom allows and used from its corner, so a step makes none. The scene target, the emissive mask target and the depth
attachments keep the exact size of the pass, because the presenter finds a map pixel by texture coordinate, and a
larger texture moves some pixels (a magnification of 1.5 puts a texel boundary on every third column). The same ten-notch
glide makes 10 textures (150 MB), one scene target for each size the view takes. The first step presents in about 16 ms and
draws in about 25 ms, since the map surfaces are made at load and kept as spares while the zoom is 1 (the depth and alpha
buffers are made at load for the largest view the limit allows), so the first wheel notch makes no buffer.

The remaining cost of a step was the software drawing of the edges the new view adds, which grew with each step from 4 to
29 ms of `draw.terrain` at the 3840x2160 view. [Drawing the new edges](#drawing-the-new-edges) spreads it over the glide.

`tests/autotest/zoom-glide.txt`-style glides of ten notches out on ETOTAL after its opening scene, one build before and one
after, two runs of each, with the machine busy (three to five other games and compilers). Worst frame and stall are from
the `perfwindow` line of the glide out, in ms; a run with another program's hitch is marked with an asterisk. Video memory
is the textures and render targets bgfx holds after the glide, in MB, and the textures made are those of the glide.

| Screen, `ZoomOutView` | Drawing | Worst frame before | after | Stall before | after | Memory before | after | Made before | after |
|---|---|---|---|---|---|---|---|---|---|
| 3840x2160, 4K | software | 51, 56 | 177*, 48 | 178, 216 | 855*, 158 | 196 | 196 | 20 | 20 |
| 3840x2160, 4K | GPU | 42, 174* | 32, 36 | 244, 2064* | 206, 206 | 406 | 275 | 101 | 11 |
| 3840x2160, 4K | GPU voxels | 58, 48 | 45, 49 | 263, 264 | 246, 242 | 573 | 450 | 131 | 51 |
| 3840x2160, Original | software | 154*, 28 | 27, 67* | 1112*, 135 | 151, 633* | 182 | 182 | 10 | 10 |
| 3840x2160, Original | GPU | 21, 22 | 16, 21 | 99, 142 | 88, 133 | 279 | 221 | 51 | 6 |
| 3840x2160, Original | GPU voxels | 27, 31 | 139*, 22 | 122, 134 | 1428*, 102 | 576 | 437 | 66 | 26 |
| 1920x1080, Original | software | 31, 32 | 30, 35 | 125, 117 | 134, 115 | 64 | 64 | 6 | 6 |
| 1920x1080, Original | GPU | 35, 28 | 27, 19 | 124, 119 | 99, 87 | 160 | 102 | 33 | 4 |
| 1920x1080, Original | GPU voxels | 41, 48 | 27, 23 | 137, 179 | 124, 132 | 289 | 234 | 42 | 16 |

The worst frame and the stall fall where the GPU draws, by about a fifth at 3840x2160 with the 4K limit and by more at
1920x1080, and stay within the spread of the runs elsewhere. A step costs about what it did, because the new edges take
most of it. The default view (the 2560x1440 limit) holds about 60 MB less video memory with GPU drawing than before, and
about 140 MB less with `GpuVoxels`. The render thread was off in these runs.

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

That is 5 to 8 microseconds a cell, about what a scroll strip costs (4.7 microseconds a cell for 12-pixel strips on a 1600x900
view). With GPU drawing about 40% of it is the first write to each memory page of the tile layer and the depth and alpha
buffers after the GPU pass took their written pages: the depth reset of the ring took 1.0 ms with GPU drawing and 0.1 ms in
software. A step also cleared the ring in the depth and alpha buffers when it moved them, about 1 ms each with GPU drawing,
and the edges were cleared again when drawn. The step now leaves the ring as it was (`RingBuffer16::Move_Area` with `clear_edges` false, the base of
`ZBuffer` and `ABuffer`), since the edges are registered as dirty areas and drawing them resets those entries first. A step's
buffer fitting fell from about 2.3 ms to under 0.1 ms at the 3840x2160 view.

A glide shows the new edges only gradually, so a draw now adds only the part of them on screen (`Tactical::Register_Undrawn_Edges`).
The largest edge drawing in one draw at the 3840x2160 view fell from 15.5 ms to about 7 ms; the total is the same, spread over
the frames the glide takes. Drawing more than is shown in each frame, up to 150,000 or 300,000 pixels, did not lower the worst
frames, because most of a step's edges come on screen in the two or three frames after its notch; it is not in the build.

The first step out from zoom 1 used to make the GPU texture of the map's tile layer (3840x4320 values) and send it whole, and
the step back to 1 made the screen tile layer's texture again; the presenter then took 10.6 ms. The GPU now keeps the
textures of both tile layers, makes the map's when the map surfaces are made at load, and sends only what was written to a
layer since it was last read ([GPU_MAP.md](GPU_MAP.md#uploads)); the first step presents in 3.7 ms. The spare map surface is
cleared when it is put aside at the end of a glide back to 1 instead of when the first step takes it. The first step still
copies the kept picture into the map's tile layer, which took about 2.8 ms, 2 ms of it to allocate and zero the new tile
layer's emissive and shadow masks. The masks of the spare surfaces now stay bound while the zoom is 1 and are cleared with
the spare when it is put aside, so the copy takes about 0.5 ms and the first presented frame after the step allocates no
mask of the composite either. With the emissive masks on, the spare masks hold about 7 MB at the default view (2560x1440)
and 17 MB at the 4K view while the zoom is 1; a glide held them before and freed them at its end.
`tests/autotest/zoom-spare-masks.txt` checks that they are bound and zero ([AUTOTEST.md](AUTOTEST.md)).

Ten-notch glides out on ETOTAL at 3840x2160 (`InterfaceScale=Auto`, `GpuRender=yes`, no frame limit, no dev mode), two runs
of the build before and after, alternating, with one other game running. The time of the glide's `Set_View_Dimensions`
calls is the sum of the `Map view` log lines of the steps; the glide out takes 5 steps with the default `ZoomOutView` and
10 with `4K`. Worst frame / total stall of the `perfwindow` line in ms:

| `ZoomOutView` | Steps, before | after | Worst frame / stall, before | after |
|---|---|---|---|---|
| Original (2560x1440) | 12.0, 12.1 ms | 2.0, 2.0 ms | 19.4 / 130, 17.9 / 130 | 18.5 / 129, 18.7 / 133 |
| 4K | 22.2, 21.8 ms | 1.5, 1.6 ms | 57.0 / 140, 64.1 / 242 | 55.8 / 130, 62.7 / 181 |

The steps cost a tenth of what they did, and the worst frame and the stall stay within the spread of the runs: the worst
frame of a glide is a draw, not a step. A frame of this scene takes 30 to 37 ms at this view on this machine, so the
2 ms of a step is within the noise of one frame.

Ten-notch glides out on ETOTAL after its opening scene (`InterfaceScale=Auto`, which is 2 here), two runs of the build before
and after, alternating, with one other game running in most runs and none of ours played; longest frame / total stall in ms
from the `perfwindow` line:

| `ZoomOutView` | Drawing | Before | After |
|---|---|---|---|
| 4K | GPU | 31.3 / 166, 30.3 / 149 | 24.5 / 216, 19.6 / 173 |
| 4K | software | 52.6 / 154, 45.6 / 157 | 38.6 / 166, 40.9 / 166 |
| Original (2560x1440) | GPU | 15.8 / 74, 16.8 / 86 | 15.9 / 93, 14.3 / 89 |
| Original (2560x1440) | software | 21.1 / 93, 19.5 / 78 | 19.4 / 78, 19.9 / 104 |

The longest frame falls by a quarter to a third at the 4K view; the stall does not, since the same edges are drawn and the
frames that draw them now lie above the median. The glide back in is unchanged. A settled frame at the 3840x2160 view takes
about 8 ms with GPU drawing, so the frames of a glide out, about 20 ms at its end, are still twice that; what remains is the
drawing of the edges the glide shows and the clearing of the depth and alpha buffers at each step.

We compared window shots of the build before and after at 21 frames of a ten-notch glide out and in (one, two or three
frames after a notch, and after the glide), as the frames left the view and after a full redraw, on XMP22S8 at 3840x2160
(`InterfaceScale=2`) and 1920x1080 with both `ZoomOutView` values, in software drawing, GPU drawing, and GPU drawing with
`GpuVoxels`, the render thread, `Bloom`, `SoftShadows` and `Shockwaves`; and on ETOTAL at 3840x2160 with `ZoomOutView=4K` in the
same three modes. All shots in software drawing on XMP22S8 are the same pixel for pixel. The others differ in at most a few
dozen pixels in one to five blocks of 16 by 16 pixels, in shots after a full redraw as well as in shots as left, and the
same differences appear between two runs of one build. `tests/autotest/zoom-glide-steps.txt` shoots the view after every
step for this comparison against a run with `OPENYR_NO_ZOOM_KEEP=1`.

We did not try showing the kept picture stretched while the edges are drawn later: such a frame would differ from a full
redraw at that frame's zoom.

### Checking the pictures

We took window shots at the settled 1920x1080 view, mid-glide, settled after the glide out and after the glide back in, with
the glide result as left, after a full redraw and after setting the zoom directly in the same game frame, on a stock skirmish
(XMP04T8) and on ETOTAL, at the 3840x2160 and 2560x1440 views, with `GpuRender` yes and no, the render thread on and off,
`SoftShadows` on and off and `GpuVoxels` on and off. Apart from the sidebar, whose animation depends on the clock, every
shot of the skirmish equals the shot of the build before the change, pixel for pixel. The shots of ETOTAL differ in a few
dozen pixels in the same three or four blocks of 16 by 16 pixels, as two runs of the build before the change do. A glide's
result equals a full redraw and, apart from those blocks, setting the zoom directly.

Before the picture was kept across zoom changes, one step at 3840x2160 to a 3840x2160 map view took about 90 ms in both drawing modes (14 ms for the two map surfaces, 9 ms for the depth and alpha buffers, 50 ms redrawing the tile layer and 8 to 15 ms presenting), and a step to the furthest zoom on XMP04T8 about 100, 250 and 85 ms for the same three parts. The change that kept the picture, still with new buffers at each step, cut the glide out on XMP04T8 at 3840x2160 from about 2,200 ms to about 1,100 ms in software drawing and from about 1,400 ms to about 925 ms with GPU drawing, and the longest frame from about 370 ms to about 235 ms in software drawing (two runs each, `zoom-glide.txt` without the frame limit).

## Start-up with a large mod

Measured with Mental Omega (790 loose maps, rules of about 2 MB) to the title menu with the menu battle on, on
a computer that had read the files before, the start fell from 6.2 s to 4.6 s. The next section has the later figures. On a first start after the computer was switched on the same build took about 20 seconds, most of it reading
the head of every loose map from the disk; that reading is what the first item below removes.

- With a mod active, the only time loose `.MAP` files are listed, the name and flags of each are kept in `mapinfo.cache` in the player's folder, with the
  file's size and time of last change. A file that changed, or a new one, is read as before.
- The outcome of each INI check is kept in `inicheck.cache` there, with a signature of the catalog and of every
  text the check read. An unchanged file gets one line in the log with its counts and its findings are not
  listed again; delete the file to have them listed. A test run always lists them, unless `[IniCheck]
  KeepInTests=yes` is set.
- The menu battle picks its map by trying maps in a shuffled order and reading each as it is tried, where it
  used to read the start positions of every listed map first; the count of each map is kept for the session.
- The loading notice names the part of the start-up in progress and shows a bar.

What remains is reading the rules for the menu battle (about 1.6 s) and its tile sets (0.7 s).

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

The `typesread` checksums of the menu battle's rules are the same before and after, the multiplayer `Sync` checksum among
them, for the plain game and for Mental Omega; the Rules, BulletTypes and All checksums differ between two runs of one
build and are left out. The string table counts, the scores found and the scenario list did not change.
`tests/autotest/startup-marks.txt` and `tests/autotest/mo-startup-marks.txt` check the step order and these checksums,
and the `mixmembers` unit test checks that a member reads the same through a view as through a file handle.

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

Every type comes out the same. The `typesread` test command checksums the rules and every type list after the
step, both as a save holds them and as the multiplayer checksum covers them. For each load above the multiplayer
checksum was the same before and after, and the saved form of every type was the same byte for byte except for
members no code sets: the wave colour of a weapon without one (now zero) and a few bytes of the projectile types
and the rules, which also differ between two runs of one build. In the test runs the INI check of the map lists its findings on every load,
about 0.2 s of the Mental Omega step that a normal game skips for a map it checked before. Building the voxel
models of the vehicle types (0.2 s with Mental Omega) is now the largest part left.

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

A voxel image is rendered once, kept run-length encoded in `VoxelStaticBuffer` (8,000,000 bytes) and
blitted from there on every later draw. A vehicle's hull is keyed by its facing, ramp and frame. In gamemd
its turret and barrel use the same kind of cache (`UnitClass::DrawAsVXL`, 0x73B470, through
`TechnoClass::Draw_Voxel`, 0x706640, with `VoxelTurretWeaponCache` and `VoxelTurretBarrelCache`).

Our turret and barrel keys are stricter than gamemd's, so a cached image is the one the draw matrix would
render: the hull's pose key, the hull facing, the turret facing, the turret frame or barrel pitch, and the
weapon slot of a multi-turret vehicle. A turret and a barrel each have a cache of their own
(`AuxVoxelIndex` and `AuxVoxel2Index`), so a barrel key never meets a hull key. A building's turret and
barrel are keyed by facing, frame and pitch, and only while both recoil offsets are zero. When the buffer
is full every cache is cleared, as before.

A turreted vehicle is assembled from its hull, turret and barrel on a 160 by 160 scratch surface and then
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

- **An animation nobody holds.** `AnimPtrTracker` lists every building, bullet and super weapon. An animation is named by one of them only after `AnimClass::Held` marked it, which every store of an animation pointer in those classes goes through (building animations and damage fires, the nuke warning, a bullet's next animation, the chrono placement marker, the drain animation). The mark remembers the object that stored the animation. The removal of an unmarked animation visits none of them, and the removal of one stored by a single object visits only that object, if it still exists. An animation stored by two different objects, and every loaded animation, visits them all.
- **An object no animation stored.** An animation names an object only after `AnimClass::Attach_To` or a warning marker stored it, which sets `ObjectClass::IsNamedByAnim`. The removal of an object without the mark calls no animation's `Detach`. The mark is never cleared, and every loaded object has it.
- **Particle holders.** A particle occupies no cell and names no object, so no removal calls a particle's `Detach`.
- **A bullet or a particle.** Units, infantry, aircraft, buildings, terrain objects and bullets have no member that can point at one, so their `Detach` is not called for it. The exception is a bullet of an interceptable type while the rules have an interceptor: units, infantry, aircraft, buildings and bullets are visited for it, because an interceptor targets such a bullet. A particle is held only by its own particle system, so the other systems are skipped for it; a particle without a system visits every system. Waves, alpha shapes, houses, teams and factories are still visited. The kind of each holder in `ObjectPtrTracker` is kept in a byte array beside it, read from the holder at the first removal that needs it, so a skipped holder is not read at all. Every addition to and removal from `ObjectPtrTracker` goes through `Track_Object_Holder` and `Untrack_Object_Holder`, which keep the array in step.
- **The short holder list.** The holders that are not units, infantry, aircraft, buildings, terrain objects, particles, bullets or animations are also kept in a second list, in tracker order. The removal of a particle, or of a bullet that no interceptor and no animation can name, walks that list alone instead of every holder. A holder whose constructor has not set its kind yet keeps the removal on the full walk.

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

The totals count, for cloak broadcasts (friendly pointers stay) and full removals apart, the visits the walk makes to the numerous kinds and the visits the lists would make instead:

| Scene | Frames | Cloak broadcasts | Walk visits | List visits | Removal broadcasts | Walk visits | List visits | Missed | Stale | Audited pointers, unlisted |
|---|---|---|---|---|---|---|---|---|---|---|
| ETOTAL intro (Mental Omega), no input | 3,000 | 589 | 1,331,545 | 23 | 8,862 | 11,108,217 | 3,087 | 0 | 0 | 13,024, 0 |
| Gedo `coop_paradoxPVP`, no input, image every 4th broadcast | 8,000 | 61,130 | 293,202,294 | 13,316 | 49,187 | 116,708,687 | 7,984 | 0 | 0 | 53,637, 0 |
| Mental Omega skirmish of six computer players (`mo-soak-skirmish.txt`) | 120,005 | 304 | 371,579 | 105 | 37,835 | 42,777,762 | 6,498 | 0 | 0 | 84,998, 0 |
| 252 regress scripts (save, load, removal, capture, mind control, transports, spawners, teams, and the first four Allied and Soviet missions) | - | 353 | 401,315 | 43 | 253,164 | 31,719,187 | 1,755 | 0 | 0 | 6,443, 0 |
| The whole regress suite, 1,327 scripts, with the list read at each holder's turn | - | 10,033 | 17,572,025 | 2,340 | 1,473,240 | 287,574,369 | 63,923 | 0 | 0 | 265,133, 0 |

The lists would make under 0.04% of the walk's visits to these kinds in every scene. The skirmish and, of the 252 scripts, the 251 with a recorded log gave the same log under the check as the one recorded without it; one more Mental Omega script, `mo-libra-reload.txt`, wrote a hang report while the older type check slowed its exit, so its totals are missing. Of the whole suite under the check, 1,309 scripts gave the recorded log. Twelve wrote a hang report while the check held the main thread for five seconds or ran into their time limit, with the log otherwise the same, and the changed ones were the two tests of the lists themselves, the two `save-mixed-units` scripts, whose object checksum then included the wall clock, and two unrelated to the lists. The other holders (houses, teams, particle systems, waves, alpha shapes, factories) are not in the lists and stay on the walk.

Two things came out of the runs. The first run of `coop_paradoxPVP` missed 9 pointers by frame 2,000: reinforcements chained their members through `Next` without `Set_Ref`, the chain was later cleared through it, and members of one team lost the entry for their team link. The audit was added after that. And the older check logged a false `DETACH CHECK DIFFERENCE` for every unit and soldier that holds an animation of an attached effect, 936,000 lines by frame 1,120 of ETOTAL, because it did not know their size; it now compares them as the skipped-holder check does.

`tests/autotest/detach-lists-removals.txt` runs the check on a small battle with cloaking units, a loaded transport, mind control, spawned missiles, a chrono legionnaire, a terror drone and a quick save and load, and expects 0 missed, 0 stale and 0 unlisted. `tests/autotest/detach-lists-driven.txt` plays the same scene without the check, so the lists drive its broadcasts, and its state hashes are those of the checked run.

**Time.** One build played each scene in turn with the lists, with the walk and no lists (`OPENYR_REFERRER_WALK=1`, the game as it was) and with the walk and the lists kept (`OPENYR_REFERRER_WALK=2`), twice each, at 1280x720 with `GpuRender=yes`, `GpuVoxels=no`, the frame limit off and no input. Four to six other games and builds were running on the machine, so the whole-logic numbers spread widely and only the `detach` phase is a clean comparison. Milliseconds a game frame, lowest and highest run:

| Scene | Frames | `detach`, walk | `detach`, walk and lists kept | `detach`, lists | Logic, walk | Logic, walk and lists kept | Logic, lists |
|---|---:|---:|---:|---:|---:|---:|---:|
| ETOTAL intro (Mental Omega) | 3,000 | 0.23 to 0.27 | 0.23 to 0.26 | 0.027 to 0.031 | 3.24 to 3.58 | 3.05 to 3.47 | 2.98 to 3.56 |
| Gedo `coop_paradoxPVP` | 8,000 | 3.03 to 3.46 | 3.67 to 3.72 | 0.32 to 0.36 | 18.0 to 21.1 | 20.5 to 20.6 | 16.4 to 18.9 |

The state hashes, one every 30 frames, are the same in every run of a scene: 101 lines in the six ETOTAL runs and 267 lines in the seven `coop_paradoxPVP` runs.

A later round played the lists and the walk in turn, twice each, with fewer programs running: no other game during the ETOTAL runs, at most two during the first `coop_paradoxPVP` pair and three or four during the second.

| Scene | `detach`, walk | `detach`, lists | Logic, walk | Logic, lists |
|---|---:|---:|---:|---:|
| ETOTAL intro | 0.157, 0.159 | 0.020, 0.016 | 2.38, 2.31 | 2.41, 2.18 |
| `coop_paradoxPVP`, first pair | 2.20 | 0.23 | 14.35 | 11.93 |
| `coop_paradoxPVP`, second pair | 4.03 | 0.29 | 22.4 | 15.6 |

The hashes were the same again. To frame 8,000 of `coop_paradoxPVP` the lists drove 110,297 broadcasts and made 88,022 visits to listed holders, where the walk made about 410 million to those kinds; on the ETOTAL intro 9,451 broadcasts made 6,240.

What keeping the lists costs does not show between the two walk columns, so it is timed directly: `OPENYR_REFERRER_TIME=1` reads the clock around every call that changes a list (a store that changes a pointer, and each object that is deleted) and adds a `detach lists keeping` line to the `detachlists` report. On `coop_paradoxPVP` that was 1,297,845 calls and 404 ms to frame 8,000, at most 0.05 ms a frame against about 3 ms saved; on the ETOTAL intro 444,466 calls and 70 ms to frame 3,000, at most 0.023 ms a frame against about 0.2 ms saved. Both figures include the clock reads and the stores made while the map loads, so the cost in play is lower.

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

A map pass that holds a draw the GPU record cannot replay is drawn in software, and the `GPU_RENDER` line counts it under `fallback`, followed by the count of each reason: `target locked outside a blit` for a draw that wrote into the locked map view itself, `blit not described` for a blitter without `Describe`, `backend not running`, or the limit of the GPU pass that refused it (`waves`, `voxel part`, `transient vertices`, `area size`, `arena rows`, `arena size`, `ring size`, `not started`, `submit failed the pass before`). `OPENYR_GPU_WHY=1` logs, for one such pass in 150, a `GPU_WHY frame` line with the counts and up to 12 `GPU_WHY kind` lines: the call stack of a surface lock no recorded blit accounts for (kind 0) or of a blit whose blitter has no `Describe` (kind 1), as addresses relative to the module base, to look up in `Game.map` at base 0x400000. `GPU_WHY blitter` names the blitter class. Two such draws were found this way on a large Mental Omega mission and now go to the GPU: the searchlight's depth glow lines, recorded as a light of the line's strength, and the rank insignia, drawn with `RLEBlitTransXlat`, which lacked `Describe`. A third was the flying text (the credits and damage numbers over objects), printed with `BitFontClass::Print` straight into the surface: on the Mental Omega mission STROPH three of four passes fell back for it. Each run of set glyph pixels is now recorded as a fill, and `GPU_RENDER` shows no fallback there. A fourth was the shadow of a shape without run-length rows, darkened by `BlitTransDarken`, which lacked `Describe` ([A large Gedo Edition battle](#a-large-gedo-edition-battle)). A fifth was the ion blast's shockwave, which `IonBlastClass::Draw_It` writes into the locked map view itself: Mental Omega's `MagneShakeWH` warhead shows 10 frames of it (`Ripple.Radius=10`), and on the mission EMIGDAL at the 3840x2160 view 10 to 140 of every 600 passes fell back for it. The shockwave is now recorded and drawn by the shader ([GPU_MAP.md](GPU_MAP.md#limits)), and the same run counts no fallback: with no input from frame 1,400 to 6,000 a draw takes 2.6 ms against 7.6 ms, and the game runs at 176 frames a second against 97 (three alternating runs each, other programs running; single runs 171 to 177 against 97).

A true-colour sprite ([TRUECOLOUR.md](TRUECOLOUR.md)) drawn in the map view also sends its whole pass to the software, because its blitter (`TrueColourBlitter` in `truecolour.cpp`) has no `Describe`. On ETOTAL at the 3840x2160 view, with PNG sheets for `SPHERE.SHP`, `PRISMHE1.SHP` and two other effects left in the game folder by a test, every pass from about frame 1,200 to 2,400 fell back: a draw took 28 to 32 ms against about 4 ms with the sheets removed, 20 to 22 ms of it in the software replay (`Replay` in `gpudraw.cpp`). Delete stray PNG sheets from a build folder before timing it.

## Zoomed out on a large Mental Omega mission

We measured the Mental Omega mission ETOTAL at 3840x2160, revealed and zoomed as far out as the build then allowed (a 4500x2531 map view), from game frame 1,400 to 4,000 with no input, with `GpuRender=yes`, `RenderThread=yes`, `CloudShadows=yes`, Enhanced HDR highlights, `GpuVoxelSmooth=yes` and the frame limit off. A draw visited about 2,940 objects, recorded about 2,100 blits and 520 voxel parts, and drew one GPU pass, with no pass drawn in software. Where the draw time went before the changes below, from one run with temporary timers around each part and a sampling profiler (ms a draw):

| Part | `GpuVoxels=yes` | `GpuVoxels=no` | Grows with |
|---|---:|---:|---|
| Recording the objects (`draw.objects`) | 3.8 | 3.6 | Objects on the map, since every object is visited, and the pixels of the shapes drawn |
| of which clearing emissive values under shapes | 1.05 | 0.3 | Rows of each shape drawn |
| of which voxels drawn in software | - | 1.0 | Voxel bodies with no cached image |
| Submitting the GPU pass at the present | 2.6 | 1.2 | |
| of which uploading the emissive mask and building the voxel mask | 1.0 | - | Pixels of the map view |
| of which the draw calls | 0.7 | 0.5 | Blits and voxel parts |
| of which uploading the depth, alpha and blit pixel stores | 0.5 | 0.6 | Blit pixels and changed rows |
| of which the voxel parts (`GpuVoxel_Submit`) | 0.25 | - | Voxel parts |
| Reading the emissive mask of the map view | 0.96 | - | Pixels of the map view |
| Background pass (`draw.terrain` and the reset of the emissive mask) | 0.6 | 0.5 | Pixels of the map view |
| Interface, HUD and frame copy | 0.4 | 0.4 | Pixels of the screen |
| `draw.total` | 8.8 | 6.0 | |

The GPU itself took about 3 ms a frame with `GpuVoxels=yes` and 1.6 ms without, as `present.gputime` gives it.

Most of the work that grows with the pixels of the view was the emissive mask, which HDR highlights keep. The map view's mask is 7,680 bytes wide, the size its surface was made for, while the zoomed view uses 4,500 of them. A row was marked as possibly holding a value until a clear covered the whole row, so after the first frame every row counted as lit. Each pass then cleared all 11 MB, every shape cleared the mask under each of its rows, and the GPU pass compared all 11 MB and sent every changed row whole, about 5 MB a draw.

Five changes, none of which changes a pixel:

- **Lit columns.** Each lit row of an emissive mask keeps the range of columns that may hold a value. A clear that covers that range unlights the row, and a clear of a lit row writes only that range.
- **Clears that change nothing.** A shape drawn with an emissive strength of zero clears the mask under it only in rows whose lit columns overlap it and hold a value there.
- **Faster compares.** Rows of the mask and of the map picture are compared 64 and 16 bytes at a time (`Bytes_Equal`, `Bytes_Are_Zero` in `tilediff.h`); the 32-bit build's inlined `memcmp` compared 4 bytes at a time.
- **Mask tiles.** The GPU pass's emissive mask is compared in tiles of 32 by 16 pixels and only the changed tiles go up ([GPU_MAP.md](GPU_MAP.md#uploads)). Upload bytes fell from 5.2 MB to 1.7 MB a draw.
- **Joined draws.** Neighbouring blit quads that share a blend state are drawn in one draw call. No such quad tests or writes depth or stencil, and quads in one draw blend in their order.

We checked this with window shots taken at three zooms (4500x2531, 3840x2160 and 1920x1080 map views) and logged `drawdigest 2` on ETOTAL and on a stock skirmish, with `GpuRender` on and off, `GpuVoxels` on and off and the render thread on and off, for the build before the changes, after each change and after all of them. Two runs of the build before the changes already differ in a few small spots (a few dozen pixels in three to nine blocks of 16 by 16 pixels, on one structure on ETOTAL and on small objects in the skirmish), and the software map digests differ between such runs too. Every pixel the changed builds differ in lies in those blocks, and with `GpuRender` on the ETOTAL map digests match draw for draw. The GPU, zoom, upload and emissive autotests gave the same logs before and after.

Measured on ETOTAL at 3840x2160 with the settings above, from game frame 60 to 4,000 with no input (the mission's opening scene holds a 1600x900 view to about frame 1,300), three alternating runs of each without the frame limit and one with it, ms a draw unless marked:

| Map view, `GpuVoxels` | Draw avg before | after | p95 before | after | Upload a draw before | after | Drawn a second, limit on, before | after |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840x2160, yes | 8.3 | 5.8 | 12.1 | 8.0 | 3.0 MB | 1.1 MB | 115 | 144 |
| 3840x2160, no | 5.2 | 4.0 | 6.5 | 5.4 | 1.3 MB | 1.3 MB | 163 | 171 |
| 2560x1440, yes | 3.3 | 2.9 | 4.8 | 4.6 | 1.5 MB | 0.8 MB | | |
| 2560x1440, no | 2.3 | 2.1 | 3.7 | 3.1 | 0.9 MB | 0.9 MB | | |

The 2560x1440 rows are two runs each. Other games ran on the computer during some runs, and the runs of one setting spread by up to 2 ms. With the frame limit on, the game held 44 to 45 frames a second in all runs; the hidden test window does not wait for the display, so the drawn rate is not what a visible window shows. `present.gputime` did not fall. It read about the same before and after with the frame limit on and at 3840x2160, and rose from 3.3 to 5.0 ms in the unlimited runs at the 4500x2531 view; we have not found why.

What is left, in the order of the time it would save: recording the objects (3.5 ms), most of it the drawing of the objects in view ([The object walk](#the-object-walk-on-a-large-mental-omega-mission)); the voxel parts take about 0.5 ms of draw calls and 0.25 ms in `GpuVoxel_Submit`; reading the emissive mask still compares the whole view (0.7 ms) where the lit columns could narrow it; the pixel store of the blits (about 700 KB) is copied and sent again every pass (0.25 ms).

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

A sampling profiler (the function and its callers about once a millisecond, tagged draw or present) and counters in the recorder gave these figures for one pass of the build before, with `GpuVoxels=yes`:

| Cost | Share | What it was |
|---|---:|---|
| Copying the pass's blit pixels into the index texture (`Fill_Index`) | 13% of the present | About 600 KB a pass (750 KB with `GpuVoxels=no`): about 420 KB for the 13 spot lights, whose 256 by 128 shapes were copied whole every pass, 110 to 250 KB of pictures blitted without run-length rows, and the runs of the glow lines |
| The translator and lighting remap stacks | about 3% of the present | 190 KB and 131 KB built, copied and sent every pass, and the remap scanned for its highest band |
| The shape atlas filling | | The 4 MB atlas was emptied one or two times in 100 passes with `GpuVoxels=no`, and 5 to 7 MB of shapes were decoded again in those 100 passes |
| The key of a prepared voxel object (`Prep_Key_Hash`) | about 6% of the draw without the present | A 64-bit multiplication for each of the key's 132 bytes, which the 32-bit build makes with a library call |
| `GetWriteWatch` and `ResetWriteWatch` for the depth, alpha and tile stores | about 7% of the present | Two system calls a store, and a page list allocated for each |
| Comparing the frame with the presenter's copy (`TileDiffClass::Compare`) | 4.5% of the present | Every row the copy to the visible surface wrote was compared across its whole width, although the build panel and the message text each cover a small part of it |

The changes:

- **Light shapes in the atlas.** A spot light's blit reads its shape from the shape atlas ([GPU_MAP.md](GPU_MAP.md#limits)), which now holds 8 MB. With the larger atlas a pass can hold 8,388,608 bytes of blit pixels outside it, where it held 12,582,912.
- **Kept translator stacks.** The stacks stay from pass to pass and go up only when they gain a table ([GPU_MAP.md](GPU_MAP.md#limits)).
- **Key hash.** `Prep_Key_Hash` hashes the key four bytes at a time in two 32-bit halves. The key is still compared byte for byte when it is found.
- **Layer lists.** `GpuVoxel_Submit` fills the per-part layer lists of the pass before instead of allocating about 390 lists a pass.
- **Write watch.** `WriteWatch_Take` lists and resets the written pages in one `GetWriteWatch` call when it resets every page, and keeps its page list between calls.
- **Row eighths.** The copy to the visible surface names the eighths of each row it wrote (`Tile_Row_Eighths` in `tilediff.h`), and the presenter's compare reads only those. A row the copy did not name in full used to be compared whole.

ETOTAL at 3840x2160, `GpuRender=yes`, `ZoomOutView=4K`, no input, no frame limit, no dev mode, game frames 1,400 to 4,000, three alternating runs of each build (ms a draw, means of the runs). Other performance runs played games beside five of the twelve runs, so the first pair, which ran alone, is given as well:

| Map view, `GpuVoxels` | Frames a second before | after | `draw.total` before | after | `draw.objects` before | after | `present.total` before | after |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840x2160, yes | 132.7 | 142.7 | 3.73 | 3.23 | 1.57 | 1.43 | 1.54 | 1.19 |
| 3840x2160, no | 122.7 | 128.2 | 4.31 | 3.93 | 2.11 | 2.11 | 1.58 | 1.20 |
| 3840x2160, yes, the pair that ran alone | 134.1 | 147.6 | 3.68 | 3.14 | 1.55 | 1.39 | 1.52 | 1.15 |
| 3840x2160, no, the pair that ran alone | 127.4 | 135.3 | 4.16 | 3.77 | 2.07 | 2.03 | 1.50 | 1.15 |
| 2560x1440, yes, one pair | 169.9 | 175.1 | 2.21 | 2.07 | 0.87 | 0.80 | 0.85 | 0.77 |
| 2560x1440, no, one pair | 161.9 | 179.0 | 2.23 | 2.00 | 0.91 | 0.85 | 0.81 | 0.67 |
| Stock battle on XMP04T8, 3840x2160 view, yes, one pair | 641 | 675 | 1.06 | 0.95 | 0.32 | 0.28 | 0.48 | 0.43 |
| Stock battle on XMP04T8, 3840x2160 view, no, one pair | 798 | 822 | 0.76 | 0.73 | 0.17 | 0.17 | 0.35 | 0.31 |

The frames a second also follow the game logic, about 3.4 to 3.9 ms a frame in these runs, which none of the changes touch.

The pictures are the same. The map digests (`drawdigest 2`) of all 3,500 draws of ETOTAL from the mission start are equal before and after, with `GpuVoxels` yes and no. Window shots at frames 400, 900, 1,500, 2,500 and 3,500 differ only in the three 16 by 16 blocks at the base of one structure where two runs of one build differ ([The object walk](#the-object-walk-on-a-large-mental-omega-mission)), and at frame 3,500 in the message text, where a slower run has dropped one more line: a message leaves after a time on the clock. `uploadverify 1` checked 10,575 texture updates of that run against the picture with no mismatch, and the `uilogic` unit test compares a texture updated from named eighths with the picture.

### A large Gedo Edition battle

The Gedo Edition co-op map `coop_paradoxPVP`, every seat filled, no input, at the same 3840x2160 view, runs at about 32 frames a second from game frame 1,500 to 4,000: the game logic takes about 20 ms a frame and a draw about 11 ms. Its draw showed two costs that ETOTAL does not:

- **Passes drawn in software.** Three to five passes in 100 fell back to the software ([GPU pass fallbacks](#gpu-pass-fallbacks)), because the darkening blitter of a shape without run-length rows (`BlitTransDarken`, the shadow of such a shape) had no `Describe`. A fallback renders every voxel part of the pass in software and replays the record, which took about 20% of the draw outside the present. The blitter now describes itself as its run-length twin does, and the `blitdescribe` unit test holds the two to the same description.
- **Visible sets.** In a battle the vehicles keep turning, so about 3.5 visible sets a pass were made ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md)), and each walked its layer and removed the hidden voxels again: about 27% of the present. The walk of a layer is now kept by its model key after the first set made from it, up to 4,194,304 voxels in all, and forgotten when the model texture is emptied.

Thread processor cycles a draw from frame 1,400 to 4,000, one run of the sampling build before and after the two changes (millions):

| | `draw.total` | `draw.objects` | `present.total` |
|---|---:|---:|---:|
| Before | 38.0 | 11.0 | 12.9 |
| After | 24.6 | 9.0 | 8.2 |

In one pair of plain runs with the same load (the game logic took 14.0 and 13.6 ms a frame), a draw took 7.8 ms before and 5.1 ms after, of which the present 2.7 and 1.8 ms, and the game ran at 40 and 43 frames a second. A second pair ran beside other games, and its two runs differed by more than a factor of two in logic time, so it compares nothing.

What was left there, in the order of the time it would save: the ion blast fallback (done: [GPU pass fallbacks](#gpu-pass-fallbacks) has it), making a visible set (`Gpu_Voxel_Visible`, about 9% of the present) and the frame compare (about 8%).

The co-op map `coop_awither` is light at this view: a draw takes about 2.0 ms and the game holds its 45 frames a second.

### Kept copies compared only after a change

After the six changes a pass still compared every kept copy with its source once: each translator table and lighting remap a blit draws through, and each spot light shape in view. On ETOTAL at the 3840x2160 view with `GpuVoxels=yes`, game frames 1,400 to 6,000, that was 166 KB of translator rows, 174 KB of remaps and 34 KB of light shapes a pass (one light in view; 32,768 bytes for each further light). A pass uploaded about 290 KB in all there: 198 KB of blit pixels outside the atlas (109 KB of pictures blitted without run-length rows and 87 KB of line runs), 58 KB of changed depth, alpha and tile layer values, 28 KB of the frame, 4 KB of depth shapes, 3 KB of new atlas images and 0.5 KB of translator rows.

The writers of those tables now count their changes, and a pass compares a copy only when the count has moved ([GPU_MAP.md](GPU_MAP.md#kept-copies)). The count moved 0.02 times a pass in that run, and the compares fell to under 100 bytes a pass. Building the translator stacks (`Build_Translator_Stacks`) took about 190,000 processor cycles a pass before and 53,000 after, in two runs beside other games; what is left is one look-up for each blit. That is about 0.03 ms of a draw of about 2.6 ms, less than two runs of one build differ by, so the frames a second do not show it. The x64 builds before and after were timed in alternating runs beside other games and compiler runs on the computer, where two runs of one build differ by up to a factor of two. The one pair with no other game gave 120.3 and 120.8 frames a second on ETOTAL with `GpuVoxels=yes` (draw 4.79 and 4.63 ms, game logic 4.44 and 4.52 ms). The bytes uploaded a draw are the same before and after, since the kept copies were already not sent: 287 KB on ETOTAL with `GpuVoxels=yes` and 431 KB with `no`, 865 to 870 KB on Epsilon 24 (EMIGDAL) and 278 KB on the Gedo Edition map `coop_paradoxPVP`, all at the 3840x2160 view. The game state hashes every 30 frames are equal before and after on all three (202, 202 and 135 lines).

The pictures are the same: the map digests (`drawdigest 2`) of 3,500 draws of ETOTAL and of 3,000 draws of a stock skirmish on XMP29U2 are equal before and after, with `GpuVoxels` yes and no; the window shots of the skirmish are identical, and those of ETOTAL differ only where two runs of the build before differ. With `OPENYR_UPLOAD_CHECK=1`, which compares every copy in every pass, ETOTAL to frame 6,000 with `GpuVoxels` yes and no, Epsilon 24 (EMIGDAL) and the stock battle on XMP04T8 logged no changed copy. A build with the count left out of `ConvertClass` and `LightConvertClass` logged three on ETOTAL and six in `tests/autotest/kept-tables-check.txt`, so the check finds a writer that does not count.

### What is left in a present

After the changes the present of ETOTAL spends about half its time in bgfx and Direct3D: a pass makes about 400 draw calls for its voxel blits, one for each blit, and each sets its own textures and uniforms. Several body blits could share a draw, since each layer already carries its own depth slice; the blit's own values (`u_blit`) would have to become per-layer rows in `vs_voxelscene.sc` and `fs_voxelscene.sc`. A shadow blit takes a stencil value of its own so that it darkens a pixel once, so shadows can share a draw only where their rectangles do not touch. We did not start this.

Smaller costs that remain: ordering the blits (`Gpu_Blit_Order`, about 4% of the present), the vertices of the blit quads (about 630 KB written and copied a pass, a quad for every blit including the voxel blits that draw none), and comparing every table of the translator stacks with its source once a pass (about 2%; now done only after a table has changed, see above).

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

Inside the walk at the 3840x2160 view, the profiler gave these shares:

| What | Share of the walk |
|---|---:|
| Emissive mask: clearing the values under each shape row by row (`Emissive_RLE_Row` with its depth test, the `Bytes_Are_Zero` row test), and copying and clearing it under turret composites (`Emissive_Copy_Rect`, `Emissive_Fill_Rect`) | 21 to 22% |
| Walking shapes for the GPU recorder (`Draw_Shape`, `RLE_Blit` set-up and row skips) | 19 to 21% |
| Recording blits and voxel parts (`Atlas_Image`, the prepared voxel look-up, list growth) | 17 to 18% |
| Screen position and depth of each object (`Coord_To_Pixel`, `Get_Z_Adjust`, `Get_Z_Fudge_Cliff`, `Get_Z_Fudge_Column`, cell heights), some of it the timers' own position test | about 20% |
| Voxel draw matrices | 4% |
| Fog and shroud look-ups | 1.4% |

The emissive values under a drawn shape are mostly set: in a test build that cleared only the columns from a row's first value to its last, that span covered nearly the whole shape and the time did not change. One change leaves every pixel as it was:

- **Emissive rows.** `Emissive_RLE_Row` indexes the mask, depth and depth-shape entries of a row directly when the row's depth entries do not run past the end of the depth buffer, instead of testing for that wrap at every pixel. A draw with strength zero skips the depth test where the value is already zero, since it would write zero over zero. The function's share of the walk fell from about 10.7% to 8.9%, about 0.08 ms a draw.

With `GpuVoxels=no`, the `voxels` phase takes about 1.2 ms a draw at the 3840x2160 view. About 4 voxel bodies a draw are drawn without the cache, and all of them are of one Mental Omega vehicle type that sets `DisableVoxelCache=yes`, which gamemd honours too; every other body was found in the cache or added to it, with about 0.2 misses a draw.

The change gave the same pictures as the build before it. We took window shots at the 3840x2160, 2560x1440 and 1920x1080 views and logged `drawdigest 2` on ETOTAL (from frame 1,400) and on the stock skirmish map XMP29U2 with three computer players, with `GpuRender` on and off, `GpuVoxels` on and off and the render thread on and off, twice with the build before the change and once with it. Two runs of the build before the change already differ, in the same 16 by 16 blocks every time: on ETOTAL in three blocks along the base of one structure at the 3840x2160 view (40 to 85 pixels, brightness steps of up to about 50), fewer at 2560x1440 and none at 1920x1080; on the skirmish in four to nine blocks around small objects in a town. Every block the changed build differs in is one of those blocks. With `GpuRender` on, the ETOTAL map digests matched draw for draw across all three runs, so there the run-to-run difference arises after the map is recorded; we have not found its cause. The game state hashes of the skirmish matched in all runs, while its map digests differ between any two runs from the second frame they log, in every mode, as do the software digests on ETOTAL in most draws. That fits a draw between two game frames placing moving objects part way by the clock; the window shots are drawn at the game frame itself. The GPU, emissive, upload, zoom, digest, camera-determinism and selection autotests gave the same logs before and after, except for counts that follow the number of draws (`uploadverify checks`, the frames `gpu-voxel-compare` samples), with no upload mismatch in either.

ETOTAL at 3840x2160, three alternating runs of each build without the frame limit and one with it, with one to seven other games running on the computer (ms a draw, mean of the runs):

| Map view, `GpuVoxels` | Draw avg before | after | p95 before | after | `draw.objects` before | after | Drawn a second before | after |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840x2160, yes | 6.8 | 7.3 | 9.5 | 12.5 | 3.4 | 3.7 | 79 | 76 |
| 3840x2160, no | 4.2 | 6.3 | 5.5 | 11.5 | 2.8 | 3.9 | 110 | 79 |
| 2560x1440, yes | 4.4 | 3.9 | 7.2 | 5.8 | 2.4 | 2.1 | 100 | 107 |
| 2560x1440, no | 2.1 | 3.0 | 3.1 | 4.1 | 1.4 | 1.9 | 142 | 115 |

The runs of one setting spread by up to 4 ms a draw (3840x2160 without `GpuVoxels`: 4.2, 7.8 and 6.8 ms after the change), far more than the change, so these runs show the load on the computer rather than the change; the profiler share above is the measure of it. The quietest run of each setting gave 5.8 and 5.3 ms (3840x2160, `GpuVoxels=yes`, before and after), 4.0 and 4.2 ms (`GpuVoxels=no`), 3.3 and 3.1 ms and 2.1 and 1.8 ms at 2560x1440.

### The emissive mask on the GPU

A pass the GPU draws now lists its writes to the emissive mask, and the GPU makes them when it needs the mask ([EMISSIVE_MASK.md](EMISSIVE_MASK.md#writes-of-a-pass-the-gpu-draws)). This also covers the copy and the mark under turret composites, which are now two list entries. At the 3840x2160 view with `GpuVoxels=yes`, the emissive mask's share of the walk fell from 19 to 20% to under 1%, and the walk, timed in the profiling build from frame 1,700, from 2.4 to 2.8 ms to 1.7 to 2.1 ms a draw. With `GpuVoxels=no` the share fell from about 3.7% to 1.3%, and the walk from 2.5 to 2.7 ms to 2.3 to 2.5 ms; there the software voxels take about 40% of the walk.

Plain runs, three of each build alternating and one with the frame limit, with up to three other games and 3 to 22 build processes running (ms a draw, mean of the runs):

| Map view, `GpuVoxels` | Draw avg before | after | `draw.objects` before | after | Drawn a second before | after |
|---|---:|---:|---:|---:|---:|---:|
| 3840x2160, yes | 4.95 | 3.79 | 2.59 | 2.09 | 102 | 108 |
| 3840x2160, no | 3.61 | 3.43 | 2.49 | 2.33 | 127 | 127 |
| 2560x1440, yes | 2.67 | 2.53 | 1.64 | 1.55 | 140 | 133 |
| 2560x1440, no | 1.91 | 1.63 | 1.29 | 1.09 | 158 | 172 |

One run at 2560x1440 with `GpuVoxels=yes` after the change took 3.97 ms; the other two took 1.88 and 1.73 ms. With the frame limit, the draw took 4.59 and 3.05 ms at 3840x2160 and 2.76 and 1.92 ms at 2560x1440, before and after.

The change gave the same pictures as the build before it, checked as for the emissive rows above: window shots and `drawdigest 2` on ETOTAL and the XMP29U2 skirmish with `GpuRender` on and off, `GpuVoxels` on and off, the render thread on and off, `Bloom` on and off, `HDRHighlights` Classic and Enhanced, and `EmissiveDebugView` on. Every 16 by 16 block the changed build differs in is one where two runs of the build before it also differ. The `maskcheck` step found no differing list and no differing GPU mask on ETOTAL across the 3840x2160, 2560x1440 and 1920x1080 views and the zoom changes between them, and on the skirmish. The GPU, emissive, upload, zoom, digest, camera-determinism and selection autotests gave the same logs, except for the frames that `gpu-voxel-compare` and `target-line-gpu` sample and the `uploadverify checks` counts, which follow the number of draws.

What is left in the walk, in the order of the time it would save: the screen position and depth of each object (about 28% of the walk after the change), worked out again every draw although most objects did not move; a cache of them did not pay ([Screen position and depth](#screen-position-and-depth)). Next is the GPU recorder's look-up of each shape in the atlas (about 5%), most of it comparing the shape's rows with the copy kept from when it was decoded, once a pass. Comparing the rows with `Bytes_Equal` instead of the inlined `std::memcmp` did not help: the rows are short, and the look-up's share rose to about 6%.

### Screen position and depth

We tried caching each object's depth adjustment between draws and did not keep it: on ETOTAL at the 3840x2160 view without the frame limit, the only cache we could prove correct made the walk slower. We timed the parts with a processor-cycle timer around each function, from game frame 1,400 to 4,000 with no input, `GpuRender=yes` and `GpuVoxels=yes`, the mission not revealed:

| Function | Calls a draw | Share of the walk |
|---|---:|---:|
| `Get_Z_Adjust`, with the bridge, tunnel and cliff fudges it calls | 740 | about 8% |
| `Coord_To_Pixel` | 4,300 | about 2%, once the timers' own cost is taken off |
| Ground height, height above ground and depth gradient (`CellClass::Get_Height`, `Get_Height_AGL`, `Get_Z_Gradient`) | 3,400 | 1 to 3% |

`Coord_To_Pixel` is a few multiplications, and a cache look-up costs as much. The profiler's 28% also counted samples of the callers around these functions. That leaves the depth adjustment, whose inputs are:

| Objects | Screen position | Depth adjustment |
|---|---|---|
| Structures | Centre coordinate and the view's scroll | `Height` and the type's turret or barrel `ZAdjust`: a few instructions |
| Terrain objects | Position | None; a still one only gets its pre-render hook in the walk |
| Animations, particles, bullets | Own coordinate (an animation attached to an object follows it) | None |
| Vehicles, soldiers, aircraft | Position, plus the blend back toward the previous frame's position between game frames (`RenderPrevCoord`, `RenderBlend`) | The locomotor's `Z_Adjust` (zero except the tunnel locomotor, which reads its dig timer and sets `IsUnderground`); the height and cell of the position; the eight-way facing, which between game frames is drawn part way back toward the previous frame's; `IsOnBridge`; for the own cell and up to 14 cells around it the ramp, a rock overlay, the tile type and subtile (the tile's pixel height), `IsOvershadowed`, `IsUnderBridge`, `WasUnderBridge`, `IsBridgeEastWest`, `Height` and the tunnel; a tethered vehicle's contact structure and its mission; the structure in a harvester's cell; the structure a vehicle is bunkered in |

Of the 740 calls a draw, about 190 repeat a call for the same object in the same draw (a voxel vehicle's body, turret and shadow each ask), about 505 are for an object with the same position and facing as at its previous draw, which always gave the same value, and about 18 are for an object that moved or is new.

A cache that holds across game frames needs those cell values in its key. Reading and comparing them for 15 cells took 1,700 to 2,000 cycles a call, about twice the 900 cycles of working the value out, because most of that work is the same cell reads. Keeping a map-wide change count instead would need every write to those cell fields to count: there are about 300 such assignments in the code, not counting the height, and ore growth changes overlays all the time.

A cache that holds for one game frame needs no cell values, since the cells change only in game logic. It needs the position and facing in its key all the same. A checking mode that worked every cached value out again found 23,560 differences in 6.3 million hits with a key of the game frame alone: the facing is drawn part way back between frames, and `AircraftClass::Draw_It` lowers the aircraft to the ground for its voxel shadow and raises it again, so one draw asks at two heights. With the game frame, position and facing in the key and the tunnel locomotor left out, a run with the frame limit had 6.6 million hits and no difference. A shipped version would also have had to clear the cache when the draws between two game frames take player input.

The walk in million cycles a draw, the same build with the cache switched on and off, two alternating runs each:

| | Draws a game frame | Walk before | after | `Get_Z_Adjust` share before | after |
|---|---:|---:|---:|---:|---:|
| No frame limit | 1 | 7.44, 7.59 | 7.56, 7.71 | 8.4% | 9.0 to 9.2% |
| Frame limit on | about 3.3 | 8.08, 8.03 | 7.47, 7.63 | 8.5% | 3.8 to 4.0% |

Without the frame limit, only the repeats within one draw hit the cache, and the facing that the key needs costs more than they save. With the frame limit the walk is about 6% shorter, but the gain depends on how many draws fit in a game frame, and the hidden test window draws more of them than a window that waits for the display.

Two changes need no cache, and we made both:

- **One value for a vehicle's blits.** `UnitClass::Unit_Draw_Voxel` opens a `ZAdjustOnceScope`, and the blits of its shadow, hull, turret, barrel and turret composite read the adjustment through `TechnoClass::Draw_Z_Adjust`, which works it out on the first call and repeats it. Aircraft do not use the scope: `AircraftClass::Draw_It` lowers the aircraft for its shadow, so the shadow and the body ask at different heights, and each asks once anyway.
- **A cheaper `FootClass::Get_Z_Adjust`.** `MapClass::operator[]` for a cell is now inline, with the off-map scratch cell in `Off_Map_Cell`, so the 30 look-ups no longer call out. `Is_Z_Fudge_Bridge` runs once and is passed to `Get_Z_Fudge_Column(bool)`, and `TechnoClass::Get_Z_Adjust` reads the facing once instead of ten times.

Both changes leave every value as it was. During development a check ran the old code beside the new on every call, and a sweep also evaluated both at eight other cells of the map for each call. The shared value against a fresh one: 7.7 million checks (ETOTAL and several hundred regress script runs, stock and Mental Omega, with bridges, cliffs and aircraft) with no mismatch. The new function against the old: 22 million calls and 9.2 million swept cells, no mismatch, with the bridge (105,000 calls), cliff (410,000), aircraft (141,000) and, in the sweep, column (4,500) fudges all non-zero. No tunnel fudge came up in either, so the tunnel path is covered only by it being unchanged apart from the inline look-up. The check is not kept in the tree.

ETOTAL at 3840x2160, `GpuRender=yes`, `GpuVoxels=yes`, no input, no frame limit, no dev mode, game frames 1,400 to 4,000, with the cycle timers, two alternating runs of each build (thousand cycles a draw):

| | `Get_Z_Adjust` calls a draw | Time in `Get_Z_Adjust` | Walk |
|---|---:|---:|---:|
| Before | 758 | 684, 725 | 7,452, 8,015 |
| One value per vehicle | 564 | 509, 598 | 7,158, 7,853 |
| Both changes | 564 | 487, 427 | 7,902, 7,276 |

`Get_Z_Adjust` falls by about 35%, from about 9.1% of the walk to about 6%. The walk itself varies by about 8% between runs of one build, more than the 0.25 million cycles saved, so its total did not measurably change.

## Main-thread costs outside the voxels

We looked for small costs on the main thread outside voxel drawing with a sampling profiler that recorded the function and its callers about once a millisecond and tagged each sample with the part of the frame it fell in (logic, draw or present). The scenes were ETOTAL from game frame 1,400 to 4,000 with no input at the 3840x2160 view (`ZoomOutView=4K`) and at the 2560x1440 view, and the two skirmish benchmarks on XMP08T2 and XMP04T8 ([Benchmark](#benchmark)) with the default zoom limit, each with `GpuVoxels=no` and `yes`, `GpuRender=yes`, no frame limit, a 3840x2160 window and the automatic interface scale.

The skirmish benchmarks run at 800 to 1,150 frames a second, with logic of 0.2 to 0.4 ms and a draw of 0.6 to 0.7 ms, so ETOTAL decides what is worth changing. There a game frame's logic takes about 3.4 to 3.8 ms in every setting. At the 3840x2160 view a draw takes 4.4 ms with `GpuVoxels=no` and 5.5 ms with `yes`, of which the present is 1.5 and 3.1 ms; at the 2560x1440 view 2.2 and 3.2 ms, of which the present is 0.8 and 1.6 ms.

What the profiler found outside the voxels and the GPU map pass, at the 3840x2160 view. A share of logic is of `frame.logic`, a share of the draw of `draw.total` without the present:

| Cost | Where | Share | About |
|---|---|---:|---:|
| Ring scans of the target search (`Scan_Threats_Ring`) | Logic | 9% | 0.3 ms a frame |
| Removal broadcast (`Detach_This_From_All`, the holders' `Detach`) | Logic | 4% | 0.15 ms |
| Casts in `FootClass::AI` (`Piggyback_Of`, the teleport test of `Is_Chrono_Warping`) and in `Evaluate_Cell` | Logic | 2.5% | 0.08 ms |
| `HouseClass::Battery_Affects`, a walk over the house's super weapons for each structure each frame | Logic | 2% | 0.07 ms |
| `HouseClass::Is_Being_Drained`, a walk over the house's structures for each power plant | Logic | 1.3% | 0.04 ms |
| `BuildingClass::Overpowerer_Count`, a walk over every soldier for each overpowerable structure | Logic | 1.2% | 0.04 ms |
| `FootClass::Is_Recruitable` from the computer houses' production | Logic | 1% | 0.03 ms |
| Message text (`TextLabelClass`, `BitFontClass::Print`) | Draw, `ui` | 5 to 10% | 0.2 ms a draw |
| The true-colour sheet of each shape drawn, looked up by an upper-case copy of its name (`Record_For` in `truecolour.cpp`) | Draw, `objects` and `ui` | 3% | 0.1 ms |
| Psychic detector lines: every structure tested for every enemy soldier and vehicle | Draw, `fx` | 2 to 4% | 0.08 ms |
| The two modern HUD icon checks of each draw (`Hud_Icon` in `Draw_Build_Area` and `Draw_Command_Bar`), each a file lookup through every MIX file | Draw | 1.5 to 2.5% | 0.08 ms |
| The GPU recorder's atlas look-up of each shape (`Atlas_Image`) | Draw, `objects` | 3 to 4% | 0.15 ms |
| Health bars, pips and selection marks (`Draw_Post_Render`) | Draw, `objects` | 2.5 to 3% | 0.12 ms |

The present's own time goes mostly to bgfx (draw submission and state hashing) and to the GPU map pass's stores, which this work left alone.

Three changes leave every picture and the game state as they were:

- **Sheet records.** Each shape keeps a pointer to its true-colour sheet record, found once, instead of making an upper-case copy of its file name and hashing it on every draw. Records are never removed, so the pointer stays valid; a shape noted again starts without one. `tests/autotest/truecolour-record-cache.txt` reports a PNG-only HUD icon and a plain shape before and after the interface has drawn them.
- **Psychic detectors.** `Tactical::Draw_Psychic_Lines` lists the player's working detectors once per draw and returns at once when there are none, instead of testing every structure for every enemy soldier and vehicle. `Is_Psychic_Seen` gives the same answer as before. The `psychiclines` autotest step logs how many order lines the last draw showed, and `tests/autotest/psychic-sensor-orders.txt` expects 0 before the orders and 2 after them.
- **Glyph runs.** `BitFontClass::Draw_Glyph` clips the rows and columns once per glyph and walks each row by runs, skipping empty bytes (`For_Each_Glyph_Run` in `bitfont.h`), instead of testing the clip and the bit of every column. The `bitfontcontract` unit test compares the runs with a column-by-column walk for 400 rows and every clip.

Three alternating runs of the build before and after for each setting, with no other game running, means of the one-second windows from frame 1,400 to 4,000 (ms; the skirmish rows cover their whole benchmark):

| Scene, `GpuVoxels` | Frames a second before | after | `draw.total` before | after | `fx` before | after | `ui` before | after | `objects` before | after |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| ETOTAL 3840x2160 view, no | 123 | 128 | 4.40 | 4.17 | 0.077 | 0.009 | 0.227 | 0.181 | 2.15 | 2.07 |
| ETOTAL 3840x2160 view, yes | 107 | 113 | 5.47 | 5.17 | 0.078 | 0.008 | 0.221 | 0.182 | 1.64 | 1.55 |
| ETOTAL 2560x1440 view, no | 170 | 164 | 2.23 | 2.18 | 0.077 | 0.010 | 0.230 | 0.190 | 0.89 | 0.90 |
| ETOTAL 2560x1440 view, yes | 139 | 147 | 3.24 | 3.00 | 0.081 | 0.008 | 0.240 | 0.189 | 0.95 | 0.90 |
| XMP08T2 battle, no | 1,137 | 1,140 | 0.60 | 0.60 | 0.000 | 0.000 | 0.075 | 0.077 | 0.071 | 0.071 |
| XMP04T8 battle, no | 837 | 858 | 0.72 | 0.70 | 0.006 | 0.000 | 0.076 | 0.073 | 0.164 | 0.153 |

`fx` and `ui` fell by the same amount in every run. The frame rates and `draw.total` follow the logic, which none of the changes touch and which varied between runs by up to 0.5 ms; the 2560x1440 view without `GpuVoxels` happened to have slower logic in the runs after the change.

We compared window shots of ETOTAL at frames 400, 900, 1,500, 2,500 and 3,500 at the 3840x2160 view with `GpuRender` on and off, and of the psychic sensor test with its order lines on screen. The GPU map digests of all 3,500 ETOTAL draws match. Every shot differs from the build before only in blocks where two runs of that build differ too: on ETOTAL at the base of one structure ([The object walk](#the-object-walk-on-a-large-mental-omega-mission)), in the psychic test in the radar's opening animation, which follows the clock.

What is left, in the order of the time it would save:

- Message text costs about 0.15 ms a draw even after the change. Most of it is drawing every glyph again each frame; keeping each message's drawn rows would save most of it.
- The atlas look-up of each shape (0.15 ms) is the GPU recorder's, in `gpudraw.cpp`.
- `Battery_Affects` and `Is_Being_Drained` are done: flags skip their walks until the first drain or charge-drain super weapon ([Game logic on large missions, December 2026](#game-logic-on-large-missions-december-2026)). `Overpowerer_Count` (about 0.04 ms a frame) still walks every soldier for each structure that is off or short of power.
- The two HUD icon checks of each draw (0.08 ms) could compare the icon's file name instead of looking the file up, if a MIX change is shown to always set the icons again.

## Target scans

`TechnoClass::Passes_Before_Disguise_Roll` ran the weapon selection and `Can_Fire` first for every candidate, 111,000 times a second in the large battle, although most candidates fail a cheap test such as the type mask or the owner. The fire test now runs after every other rejection in that function, and the type mask test runs right after the limbo and strength test. Every test involved only reads (the fire test, the weapon choice, the line of fire, the range and the capture and parasite checks draw no random number and assign nothing), so the targets chosen and the random draws are the same. A shadow build that ran the old order beside the new one on every candidate and compared the result and the random draw count checked 12.6 million candidates of the 7200-frame large battle with no mismatch; it is not kept in the tree. In the large battle `frame.threat` fell from about 0.82 to about 0.08 ms a game frame and weapon selects from 111,000 to about 600 a second.

A map-wide scan (a hunt order) visits every object on the ground. In the late-game benchmark (7 computer houses, 1,519 objects) 30,588 such scans visited 29.3 million objects in three minutes. About 68% failed the movement zone test, 16% passed every test and cost about 3,000 cycles each (the fire test about 1,400, the weapon choice twice, the threat score), and the rest failed a cheaper test. The zone test now runs right after the limbo and type tests, so most rejected objects are not read any further. The distance to a candidate is measured only when the scan has a range limit, which a map-wide scan does not. The weapon choice made against a candidate by the rejection tests is handed to `Target_Threat` and not made again, and the bridge test in `Passes_After_Disguise_Roll` reads the two cells only when the two objects differ on a bridge. Every moved test only reads, so the targets chosen and the random draws are the same. A shadow build that ran the old rejection tests beside the new ones checked 44.4 million candidates in the late-game benchmark (30,588 full scans, 4.6 million handed-over weapon choices) and 12.8 million in the large battle (57,516 full scans) with no mismatch; it is not kept in the tree. In the late-game benchmark, mean `frame.threat` fell from about 0.95 to 0.85 ms, the worst frame from 207 to 180 ms, and weapon selects from 163,000 to 136,000 a second (two runs each).

## Document-drawn HUD

`HudFramework=yes` keeps one RmlUi document on screen for the whole match (docs/INGAME_UI.md). Two phases time its cost: `frame.ui` is `UIShell.Tick`, which holds the HUD data update and RmlUi's two update passes, and `present.ui` is `UIShell.Render_Overlay` inside a present. The counter `hud changes` counts the interface passes after which the document showed a changed value, and `ui upload bytes` and `ui uploads` count the bytes and the texture creations and updates the documents sent to the GPU.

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

On the Mental Omega Epsilon mission ETOTAL, played without input to frame 6,000 at 1280x720 with `GpuRender=yes`, `GpuVoxels=no`, the frame limit off and the Perf lines on, a game frame's logic took 5.0 to 5.7 ms on average. About 2,800 objects run their AI each frame. Where it went, from the Perf lines and a sampling profiler that recorded the function and its caller about once a millisecond while logic ran:

| Phase | ms a frame | Share of logic | What spends it |
|---|---:|---:|---|
| `threat` | 1.6 to 1.9 | 32% | 31 target scans a frame walk about 21,000 ring cells; the walk itself is 1.4 to 1.7 ms of it |
| `building` | 1.7 to 1.9 | 33% | Base defences' target scans, and the count of soldiers overpowering a structure: about 12% of all logic, a pass over every unit, soldier and aircraft for each overpowerable structure each frame |
| `infantry`, `unit` | 1.1, 1.0 | 23%, 20% | Spread over movement, vision and weapon choice; no single function above 2% |
| `detach` | 0.8 | 16% | 39 removals a frame, mostly particles and bullets, each a walk over about 3,000 holders |
| `other` | 0.8 | 15% | Particle systems, bullets and animations |

Frames whose logic took over 30 ms were mostly not slow work. A per-frame check of the thread's processor time against the clock showed the game thread not running for most of such a frame while other programs used the machine. The frames that did that much work were one-offs: the mission start (reshrouding and revealing the map, 21 and 26 ms, and removing 4,975 overlay objects, 23 ms), a trigger that gives a group of units to another house (11 ms, and 535 target scans in that frame, 17 ms), and a time-freezing super weapon at about frame 1,010 whose blast reached several hundred objects (38 to 52 ms).

Four changes leave the game state the same:

- **Ring scans.** A ring cell with no occupier is no longer passed to `Evaluate_Cell`, which finds nothing there, and `Evaluate_Just_Cell` is called only for a computer house at a difficulty that destroys walls, the only case where it returns a value.
- **Overpowering soldiers.** `BuildingClass::Overpowerer_Count` walks `Infantry` instead of `Technos`. Only soldiers overpower, and the two lists hold the same soldiers whenever the count is taken.
- **Removal broadcast.** The kind of each holder is kept beside `ObjectPtrTracker` ([Object removal broadcast](#object-removal-broadcast)). While recording, the visit count used to take a second walk over every holder, which the `detach` phase and the overlay's logic time included; the walk now counts its own visits.
- **Slow frame counts.** The `logic over 20 ms`, `logic over 33 ms` and `logic over 50 ms` counters ([Perf lines](#perf-lines)).

Each change was compared with the build before it on ETOTAL and EMIGDAL to frame 6,000 (a `hash` every 30 frames, 200 lines each) and on the `camera-determinism-still.txt` skirmish (35 lines): every line was the same. During development the ring scan ran the old walk beside the new one, with the random-number state put back between them: 186,000 scans gave the same target, value and result. `OPENYR_DETACH_CHECK=1` over ETOTAL checked 230 million skipped visits with no difference, and a check of every cached holder kind against the holder found no difference.

Two batches of three alternating pairs of ETOTAL runs, before and after, with two to four other games running on the machine. The table gives the means of the second batch (ms; a frame count is per run of about 5,400 frames):

| | Logic average | p95 | Worst | Frames over 20 ms | over 33 ms | over 50 ms |
|---|---:|---:|---:|---:|---:|---:|
| Before | 5.7 | 10.8 | 48 | 4.3 | 1.7 | 0.3 |
| After | 4.0 | 8.4 | 53 | 3.0 | 1.7 | 0.7 |

In the first batch the averages were 5.5 and 4.1 ms; one of its pairs had other load in both runs and gave 108 and 69 frames over 20 ms. The worst frames are the one-off frames above and frames where the game thread did not run, so they did not change. `threat` fell from 1.95 to 1.34 ms, `building` from 1.89 to 1.09 ms and `detach` from 0.85 to 0.37 ms.

What was left: the ring walk itself (about 1 ms), `HouseClass::Battery_Affects` (2% of logic), `HouseClass::Is_Being_Drained` (1%), the `Map` cell lookup and `In_Radar` (4%), the cross-cast to `IPiggyback` in `FootClass::AI` (1%), and the clock reads of the per-object and per-candidate scopes while recording (about 9% of logic). The next section says which of these are done: the two house walks, the cast, `In_Radar` and the clock reads are, the ring walk is the rest.

## Game logic on large missions, December 2026

A second pass over the game logic used ETOTAL and EMIGDAL as before, and added the heaviest Gedo Edition co-op maps (every seat filled, no input, 8,000 frames), the late-game benchmark with seven computer houses and the large battle. All runs were at 1280x720 with `GpuRender=yes`, `GpuVoxels=no`, the frame limit off, the Perf lines on and the autotest detail log off (`detaillog 0`); with the detail log on, formatting and writing its lines took about 5% of logic on ETOTAL.

Each change leaves the game state the same:

- **Cell occupancy filter.** A ring scan read every cell of its square to find the few with an occupier, and each read missed the cache: 10% of all logic on ETOTAL. `CellOccupancyBits` (`map.h`) holds one bit per cell location. A clear bit means the map has a cell there with no occupier on the ground or on a bridge, and the scan skips it without reading the cell. `CellClass::Occupy_Down` sets the bit, the scan clears the bit of a cell it read and found empty, and a location without a cell keeps its bit set, so the scan still reads it as before. `Refresh_Cell_Occupancy` rebuilds the bits after `Invalidate_Cell_Occupancy`, which every change to the slots of `Map.Array` calls: allocating, freeing and re-initialising the cells, resizing the map, and loading a game. `MapClass::In_Radar` is inline now.
- **Removal broadcast.** The rules in [Object removal broadcast](#object-removal-broadcast): no animation is visited for an object no animation stored, no particle is visited at all, a particle visits only its own system, a bullet visits units and structures only when an interceptor could have targeted it, and bullet and particle removals walk the short holder list.
- **Base centre.** `HouseClass::Recalc_Center` asked for the price of every structure, and each price read every structure of the house for its factory plant bonus. The price is now worked out once per structure type in a pass. On Gedo coop_paradoxPVP (about 1,700 structures) this was 3.6% of logic.
- **Flags for rare states.** `HouseClass::Is_Being_Drained` walked every structure for each power plant each frame, `HouseClass::Battery_Affects` walked the house's super weapons for each structure each frame, and `AircraftClass::Airstrike_Caller` walked every object for each aircraft. `TechnoClass::DrainsExist`, `SuperClass::ChargeDrainsExist` and `TechnoClass::AirstrikesExist` are false until the first drain, the first switched-on charge-drain super weapon and the first airstrike plane of the scenario; while one is false its walk is skipped. A load sets all three, and `Clear_Scenario` resets them after it has deleted every object and house.
- **Piggyback lookup.** `Piggyback_Of` calls the locomotor's `IPiggyback::As_Piggyback` (`ipiggy.h`) instead of a `dynamic_cast` across the class hierarchy, which every unit and soldier made each frame.
- **Timing.** `LogicClass::AI` reads the clock once per object instead of twice: an object's time runs from the end of the object before it. With recording on, the clock reads were about 10% of the recorded logic time; this removes about a quarter of them.

How it was checked. The `hash` lines (one every 30 frames) of the branch and of dev were compared on ETOTAL and EMIGDAL to frame 6,000 (202 lines each), on Gedo coop_awither and DYZ to frame 8,000 (268 lines each), on the late-game benchmark (361 lines), the large battle (241 lines) and the `camera-determinism-still.txt` skirmish (36 lines): every line was the same. `OPENYR_OCCUPANCY_CHECK=1` reads every cell a scan skips and logs `CELL OCCUPANCY CHECK DIFFERENCE` for one that is missing or occupied; `OPENYR_DETACH_CHECK=1` is described in [Object removal broadcast](#object-removal-broadcast). Both switches were on for ETOTAL (110 million skipped cells, 280 million skipped visits), EMIGDAL (215 million and 1,065 million), and coop_awither and DYZ to frame 1,500, with no difference logged. `tests/autotest/removal-and-scan-skips.txt` is a small battle to run with both switches.

Two dev runs of one scene do not always give the same hashes, which limits what a comparison can show there. Gedo coop_paradoxPVP differs between two dev runs from frame 330 every time, so it was used for timing only. One of three dev runs of EMIGDAL differed from the other two from frame 810; the three runs of the branch matched the other two.

Logic time, ms a game frame, dev and the branch run in turn with no other game running:

| Scene | Frames | Runs each | dev | Branch | Change | What fell most |
|---|---:|---:|---:|---:|---:|---|
| ETOTAL | 6,000 | 3 | 3.10 | 2.48 | -20% | `building` 0.86 to 0.63, `ring` 0.73 to 0.54, `detach` 0.33 to 0.18 |
| EMIGDAL | 6,000 | 2 of 3 | 3.94 | 2.88 | -27% | `building` 1.59 to 1.01, `ring` 1.01 to 0.64, `detach` 0.61 to 0.29 |
| Gedo coop_awither | 8,000 | 1 | 5.02 | 3.39 | -32% | `building` 2.72 to 1.75, `ring` 1.81 to 1.08 |
| Gedo DYZ | 8,000 | 1 | 5.82 | 4.00 | -31% | `building` 3.04 to 2.01, `ring` 1.77 to 1.28 |
| Gedo coop_paradoxPVP | 8,000 | 1 | 14.64 | 11.69 | -20% | `detach` 4.81 to 1.70; frames over 20 ms 1,167 to 370 |
| Late-game benchmark | 10,800 | 1 | 4.83 | 4.52 | -6% | `detach` 0.13 to 0.07; `pathfind` is 2.2 of it and did not change |
| Large battle | 7,200 | 1 | 0.25 | 0.24 | | |

On ETOTAL the median of the per-second p95 values fell from 4.4 to 3.6 ms. Its worst frame (51 to 58 ms) and its frames over 20 ms (7 a run) are the one-off frames listed in the section above and did not change. The first EMIGDAL pair is left out: other load during its dev run gave 6.06 ms against 3.21 ms.

Where structures spend their time, measured on the branch with temporary counters (frames 1 to 6,000):

| Scene | Kind of structure | A frame | Share of `building` | Microseconds per structure | Of that: target scan |
|---|---|---:|---:|---:|---:|
| ETOTAL | Armed | 209 | 57% | 1.83 | 55% |
| | Factories | 39 | 8% | 1.39 | 0 |
| | Power | 77 | 6% | 0.52 | 0 |
| | Other | 297 | 29% | 0.65 | 0 |
| Gedo DYZ | Armed | 821 | 53% | 1.25 | 61% |
| | Factories | 81 | 13% | 3.06 | 0 |
| | Power | 95 | 2% | 0.49 | 0 |
| | Other | 1,441 | 32% | 0.43 | 0 |

Target scans are about a third of `building` on the branch (31% on ETOTAL, 32% on DYZ); in dev the ring walk was larger, so their share was higher. The rest is work every structure does each frame, so the number of structures matters as much as the range of the defences. The ring walk that is left, without the evaluation of the candidates it finds, is 0.12 ms a frame on ETOTAL and 0.40 ms on DYZ.

What is left, as shares of logic: on ETOTAL the clock reads of recording (roughly 8%), the ring walk (4%), `Update_Radar_Position` and the shroud lookups under it (3%), and `BuildingClass::Overpowerer_Count` (1%; 4% on coop_awither, a pass over every soldier for each structure that is off or short of power). On coop_paradoxPVP: the removal broadcasts of cloaking units and soldiers (about 60,000 in 8,000 frames, each a walk over about 8,000 holders), path searches (2.3 ms a frame), and the sorted insert into the map layers for each new animation (2.5%).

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

- **Link-time optimisation** alone gains 1 to 7% in frame rate. Its hash lines equal the plain build's in every run.
- **Profile-guided optimisation** takes a quarter off game logic (20 to 27%) and 3 to 10% off drawing where the
  processor does the drawing; on EMIGDAL, where the GPU map pass is three quarters of a draw, drawing does not change.
  Its hash lines equal the plain build's in every run, including the four scenes the profile was not recorded on. The
  profile was recorded on Unthinkable to frame 3,000 with `GpuVoxels` on and off, the stock large battle
  (`bench-large-battle.txt`) and Gedo coop_paradox to frame 2,500, which takes about 17 minutes with the instrumented
  build. The link compiles the fifth of the functions that the profile saw run for speed and the rest for size, and
  `Game.exe` shrinks from 19.0 MB to 13.5 MB, so a scene unlike the training set runs code that was optimised less.
- **The 64-bit build** takes 8 to 20% off game logic and about 15% off drawing. Drawing gains most where it does
  64-bit integer work: the software voxel drawing of `GpuVoxels=no` (1.04 to 0.32 ms a draw) and the GPU map pass on
  EMIGDAL (16.2 to 6.0 ms a draw).
- **Both together** add up: 31 to 61% more frames a second.

The 64-bit build does not play the same game as the 32-bit build. Each repeats its own hash lines in every run, and
the two agree on coop_awither and DYZ to frame 4,000, but their hashes part on Unthinkable at frame 5,556, on EMIGDAL
between frames 4,651 and 4,680, and on coop_paradoxPVP between frames 1,861 and 1,890. On Unthinkable, one frame
before the first different hash the saved state of nine projectiles already differs in the last bits of their
velocity, and the first different event is where a missile leaves its smoke. A homing projectile steers with
double-precision math through the C runtime (`std::sin` in `BulletClass`, and the angle and length functions of its
velocity), and we take the 32-bit and 64-bit runtimes to round some of those results differently; we have not narrowed
it to one function. [BUILDING.md](BUILDING.md#why-the-build-is-64-bit-only) lists what follows for network games,
replays, saves and movies.
