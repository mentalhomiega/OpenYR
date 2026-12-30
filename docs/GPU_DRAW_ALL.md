# Drawing everything on the GPU (design)

Our goal is that the GPU draws everything the player sees and the processor runs only the game. Today the GPU
draws the map view's objects ([GPU_MAP.md](GPU_MAP.md)); the processor still draws the ground, most of the
in-game interface, the movies and several full screens. This note lists what the processor still draws, what
that costs, which of it causes single slow frames, and the order in which we propose to move it.

Two reasons drive the order. Our development PC has a fast processor (a Ryzen 7 7800X3D), so averages measured on
it hide what a slower PC pays for every pixel the processor writes. And a part drawn in software can cost one very
long frame when it has to be drawn again whole, which a player sees as a hitch even on the fast PC.

The software renderer stays as the classic look (`GpuRender=no`), as the reference for the picture checks and as
the fallback on a renderer other than Direct3D 11. Each stage is behind a `[Video]` key until it is measured.

## What the processor still draws

All of this is in the modern interface with `GpuRender=yes`, the default. Costs are from the Mental Omega mission
ETOTAL (Epsilon 22) at 3840x2160 with a 3840x2160 map view (`ZoomOutView=4K`, the furthest zoom without debug
mode), game frames 1,400 to 4,000 with no input, `VSync=no`, `FrameRateLimit=0`, `RenderFrameRate=240`, as means of
the per-second `Perf` averages. Five other test games ran on the PC during that run, so read the times as upper
values. A draw took 2.51 ms in all (`draw.total`), 205 draws a second.

### The map view

| Part | Code | When it is drawn | Cost |
|---|---|---|---|
| Tile layer: ground tiles, smudges, overlays (ore, walls, bridges), terrain objects, tile shadows, still buildings, fogged objects | `Tactical::Render` background pass: `Render_Tiles`, `Render_Fogged_Objects`, `Render_Overlays`, `Render_Tile_Shadows`, and `Ground_Objects_In` for the terrain objects and buildings | The strips a scroll brings in, the cells and areas flagged as changed, and the whole view on a full redraw | 0.04 ms a draw on average (`draw.terrain`). A full redraw takes 70 to 90 ms at this view and 141 ms on SARCHE ([Slow frames](#slow-frames)) |
| Depth buffer | `Tactical::Wipe_Depth`, and every tile and layer blit writes its depth | With the tile layer | In `draw.terrain` |
| Alpha buffer: shroud, fog, alpha lights | `Tactical::Render_Shroud`, `CellClass::Draw_Shroud_Or_Fog_Shape`, `AlphaShapeClass::Draw_All` | With the tile layer | 0.007 ms a draw (`draw.shroud`); 11 to 35 ms of a full redraw |
| Upload of the three | `gpumap.cpp`, in named rectangles ([GPU_MAP.md](GPU_MAP.md#uploads)) | After each of the above | Part of `present.upload` (0.44 ms a draw); 9 to 16 ms after a full redraw |
| Voxel pictures of vehicles and aircraft (`GpuVoxels=no`, the default) | `TechnoClass::Draw_Voxel`, the voxel picture cache | When a picture is not in the cache: a new facing, a new type | 0.025 ms a draw (`draw.voxels`): 8,800 voxel draws a second, one of them a cache miss |
| Recording the object pass: the walk over the objects, the blit records, pixels copied for frames outside the atlas | `Tactical::Draw_Objects`, `gpudraw.cpp` | Every draw | 1.20 ms a draw (`draw.objects`), the largest part. It is recording, which stays on the processor until draws are kept across game frames ([GPU_MAP.md](GPU_MAP.md#draw-keys)) |
| Line pixels: dashed, horizontal and vertical lines, lasers, bolts, trails, selection brackets | `XSurface::Draw_Line`, `Draw_Dashed_Line`, `gpudraw.cpp` (`GpuDraw_Line_Pixel`) | Every draw that shows them. The record carries each pixel's depth and the shader tests it; plain lines from `XSurface::Draw_Line` have none | In `draw.objects` and `draw.fx` (0.035 ms) |
| Health pips, brackets and other marks of selected objects | `TechnoClass::Draw_Post_Render`, `Draw_Pips`, `Draw_Health_Bar` | Every draw, one blit a pip | 15 blits a selected unit; 7.5 ms a draw for 1,521 selected units ([A very large selection](#a-very-large-selection)) |
| Emissive mask of the map view (HDR highlights) | `emissive.cpp` | With each blit that has a strength | Not measured in this run |
| The whole object pass | `Replay` in `gpudraw.cpp` | A pass the GPU cannot draw ([GPU_MAP.md](GPU_MAP.md), fallbacks) | 40.8 ms a draw against 12.7 ms on the GPU for a pass of 22,800 blits ([A very large selection](#a-very-large-selection)); earlier cases are in [PERFORMANCE.md](PERFORMANCE.md#gpu-pass-fallbacks) |
| Chronoshift screen effect | `Tactical::Draw_Chrono_Screen_Effect`, `Draw_Chrono_Swirl` | Every draw while the effect runs; the pass is then drawn in software | Not measured |

### The in-game interface

`HudFramework` is `no` by default, and with it the processor draws the whole interface into the frame, 16 bits a
pixel. With `HudFramework=yes` documents drawn by the GPU replace most of it ([INGAME_UI.md](INGAME_UI.md)).
On ETOTAL the interface took 0.21 ms a draw (`draw.ui`) and 0.04 ms (`draw.hud`) with the default.

| Part | Code | When it is drawn | With `HudFramework=yes` |
|---|---|---|---|
| Panel copy into the frame, with its blend over the map | `Draw_Panels`, `Blit_Hud_Panel` | Every draw | A document |
| Command bar and its buttons | `Draw_Command_Bar`, `Buttons->Draw_All` | Every draw | A document |
| Message list, super weapon timers, frame rate counts, replay label, tooltip | `MessageListClass::Draw`, `Tactical::Draw_Super_Timers`, `Draw_Frame_Rates`, `CCToolTip::Draw` | Every draw while shown | Documents |
| Panel body, credits, mission timer | `Draw_Hud_Panel`, `SidebarClass::Draw_It`, `Graphic_Logic`, `Draw_Credits_Tab` | On change | The panel is still drawn in software and a document shows it |
| Build icons | `StripClass::Draw_It` | On change, which during production is every clock step | Drawn in software, sent as changed rows |
| Radar | `RadarClass::Draw_It`, `Plot_Radar_Pixel`; `Compute_Radar_Image` on a load or resize | Changed cells; whole on a load or resize | Drawn in software, sent as changed rows |
| Power bar | `Draw_Power_Bar` | On change | Drawn in software, sent as changed rows |
| Super weapon bar, side counters, frame graph | `Super_Bar_Draw`, `Sidebar_Counters_Draw_Panel`, `Draw_Frame_Graph` | Every draw while shown | Still drawn in software |
| Frame to the GPU | `Fill_Map_Layer_Key`, `Update_Visible_Surface`, `Upload_Keyed_Frame` | Every draw: the key fill and the copy for the blocks written, then a compare and a widening of the changed tiles | No work for a part that became a document |

### Movies and full screens

None of these has a `Perf` phase, and we measured none of them.

| Part | Code | Processor work |
|---|---|---|
| Bink movies | `binkmovie.cpp`, `bink/binkrgb.cpp` | Decoding, colour conversion from YUV by table, and a nearest-pixel stretch to the frame, every movie frame, on the main thread |
| VQA movies | `vqa.cpp`, `movies.cpp` | Decoding to 16-bit pixels and the stretch |
| Radar movies | `BinkIngameMovieClass` | Decoding and a stretch onto the panel |
| Loading screens | `loadscreen.cpp` | Scaling and blurring the picture once a load, then a smooth blit of the changed part and a copy of the whole frame at each progress step |
| Score screen, credits roll, mission select, older progress screen | `score.cpp`, `egos.cpp`, `wdtsel.cpp`, `progress.cpp` | Software drawing and whole-frame copies |
| Menus | `ui/screens`, `ui/rml` | None: documents drawn by the GPU |

### What must stay readable by the processor

- The game's own data. Clicks, selection and the radar read cells and objects (`Tactical::SelectableObjects`,
  rectangles, `RadarTracking`), never pixels of the frame.
- The software tile layer, depth buffer and alpha buffer, for `GpuRender=no`, for `gpucheck` and `gpureplay`, and
  for a pass that falls back. Once the GPU draws the layer they are made only for those.
- Map previews, which are saved or sent as data (`preview.cpp`, `mapgen.cpp`, `netshare.cpp`), and the click map
  of the mission select screen.
- The player's screenshot (`ScreenCaptureCommandClass`), which reads the visible surface and the software map
  surface. Every part that moves to the GPU needs a GPU read-back there. We did not check what the screenshot
  shows today for a map the GPU drew.
- Voxel pictures for the classic look and for the build icons that show a voxel.

## Slow frames

### The slow sample log

`code/slowdraw.cpp` names what a slow frame did. The autotest step `slowdraws <ms>` logs a `SLOW_DRAW` line for every
game frame, draw and present that takes at least that long, with its phases and the events noted since the draw
before. `drawstats <start|report>` gives the mean, the median, the 99th and 99.9th percentile and the worst of a
window, and counts its events ([AUTOTEST.md](AUTOTEST.md)). The events:

| Event | Noted where | Meaning |
|---|---|---|
| `fallback (<reason>)` | `Count_Render` in `gpudraw.cpp` | The map pass was drawn in software |
| `layer redraw` | `Tactical::Render` | The whole tile layer was redrawn |
| `redraw asked (rva .. rva ..)` | `GScreenClass::Flag_To_Redraw` | The first request for more than a dirty redraw since the last draw, with the two callers' addresses relative to the module base. `scratch-agent/gpu-draw-all/rva.py` looks them up in `OpenYRGame.map` |
| `large upload` | `Update_Texture` in `gpumap.cpp`, `Count_Upload` in `bgfxbackend.cpp` | One texture update of 2 MB or more |
| `atlas full` | `gpudraw.cpp` | The pass's shape atlas filled; the next pass empties it |
| `voxels full` | `techno.cpp` | The store of rendered voxel pictures filled; every picture is rendered again at its next draw |
| `texture made` | `bgfxbackend.cpp` | A texture or target was made |

A new cause of a slow draw should note an event (`Slow_Draw_Note`), so the log names it.

### What sets them off

Four Mental Omega missions, game frames 80 to 4,000 with no input at 3840x2160 and the furthest zoom (the opening
scenes hold their own smaller view to about frame 1,300), with `slowdraws 15`. One run each, 2026-12-23, with two to
seven other test games on the PC:

| Mission | Draws | Draw mean | 99th | 99.9th | Worst | Layer redraws | Worst frame interval | Passes in software |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| ETOTAL (Epsilon 22) | 17,622 | 2.51 ms | 7.19 | 27.95 | 119.5 | 7 | 140 ms | 0 |
| EMIGDAL (Epsilon 24) | 18,508 | 1.78 | 5.30 | 12.37 | 131.9 | 7 | 143 | 0 |
| SARCHE | 22,761 | 1.12 | 2.44 | 6.23 | 186.1 | 4 | 196 | 0 |
| AINSOMNIA | 17,622 | 2.32 | 7.61 | 15.73 | 126.3 | 11 | 130 | 0 |

In all four the worst draws are redraws of the whole tile layer: 70 to 90 ms in `draw.terrain` and 11 to 23 ms in
`draw.shroud` at the 3840x2160 view (141 and 35 ms on SARCHE), followed by 9 to 16 ms of upload. Every draw over
100 ms in these runs is one. What asked for them:

| Asked by | Missions | Draw |
|---|---|---|
| The start and the end of a lightning storm (`IonStormClass::Update_Special_Lighting`), which change the tint of every palette | ETOTAL, twice | 116 and 120 ms |
| An ambient light step the deferred fade cannot scale, and the redraw when a fade has settled (`LogicClass::AI`) | ETOTAL, AINSOMNIA | 113 to 126 ms |
| A lighting trigger action (`TActionClass::operator()`) | EMIGDAL four times, AINSOMNIA twice | 37 to 110 ms |
| A change of the visible map (`MapClass::Set_Local_Dimensions`) | ETOTAL, AINSOMNIA | 107 and 118 ms |
| The shroud growing back (`DisplayClass::Encroach_Shadow`), once a minute | SARCHE, four times | 150 to 186 ms |
| The reshroud trigger action (`TAction_RESHROUD_AT`) | ETOTAL | 47 ms at the opening scene's 1600x900 view |
| A zoom step: the script's own, and the scripted camera | All | 108 to 132 ms for the first step on a screen |

The game logic has its own long steps, which GPU drawing does not change: 107 and 105 ms on ETOTAL at frames 501
and 522 in the objects' own step, 56 ms on EMIGDAL and 65 ms on AINSOMNIA with most of it in trigger actions, and
30 to 41 ms in team work.

The same causes on a stock map (XMP04T8 against three computer players, same settings,
`scratch-agent/gpu-draw-all/spike-triggers.txt`), each in its own window, one run with eight other processes of
ours and of other tests on the PC:

| Window | Draw mean | 99.9th | Worst | What the worst draw did |
|---|---:|---:|---:|---|
| Standing view | 0.86 ms | 2.22 | 2.22 | |
| Scrolling sideways, then diagonally | 1.80, 1.84 | 11.68, 9.51 | 11.68 | Drew the strips the scroll brought in |
| Jump of the view to another part of the map | 1.41 | 85.45 | 85.45 | Drew the whole view as new strips: terrain 64 ms, shroud 12 ms. Three such draws, no `layer redraw` event |
| Revealing the whole map | 1.54 | 203.78 | 203.78 | Layer redraw: terrain 153 ms, shroud 14 ms |
| Ambient light changes by trigger action | 1.37 | 111.75 | 136.47 | Three layer redraws of 107 to 136 ms |
| Device lost and restored | 1.78 | 338.18 | 338.18 | Remade 13 textures (338 ms), then a layer redraw (139 ms) |

No pass was drawn in software in any window. The script's zoom steps asked for views past the `ZoomOutView` limit and
changed nothing, so a zoom step is measured only in the missions above.

Slow draws that noted no event: presents in which `Backend_End_Frame` waited 17 to 71 ms (seven on ETOTAL), which
we take for the other games' use of the GPU, and one draw on EMIGDAL with 48 ms in `draw.objects` that we could not
explain.

### A very large selection

A map pass takes six vertices of 72 bytes for each blit from bgfx's transient vertex buffer, which held 6 MB:
under 14,000 blits. A selected unit shows about 15 blits of health pips and brackets, so a selection of some 900
units in view passed that, the GPU refused every pass (`transient vertices`) and the software drew them. This was
the hitch reported for a move order to a whole army at the furthest zoom. The buffer now holds 32 MB
(`TRANSIENT_VERTEX_BYTES` in `bgfxbackend.cpp`), about 77,000 blits.

1,521 units (E1 and MTNK) on XMP04T8 at 3840x2160, selected with one drag box, then ordered across the view twice
(`tests/autotest/perf-mass-move-large.txt`), one run each:

| Stage | Measure | Before | After |
|---|---|---:|---:|
| Selected, standing | Draw, mean / worst | 40.8 / 54.7 ms | 12.7 / 19.8 ms |
| | Game frame interval, mean / worst | 43.8 / 57.9 ms | 22.4 / 28.9 ms |
| | Passes in software, of 60 draws | 60 | 0 |
| 26 game frames after the first order | Draw, mean / worst | 56.0 / 64.5 ms | 15.3 / 20.0 ms |
| | Game frame interval, mean / worst | 98.3 / 350.5 ms | 61.3 / 352.1 ms |
| | Logic of the order's frame | 291.7 ms | 335.2 ms |
| Moving | Draw, mean / worst | 42.4 / 64.8 ms | 11.6 / 17.0 ms |
| | Game frame's logic, mean / worst | 37.1 / 85.4 ms | 33.8 / 74.2 ms |

The frame interval is 22.22 ms when the game keeps its pace. `tests/autotest/gpu-mass-select.txt` checks that no
pass of the selection is drawn in software, and `gpu-mass-select-check.txt` that the GPU's picture of its 22,811
blits has no pixel that differs from the software's.

What is left after the fix is not drawing by the processor:

- **Path searches.** The frame that takes the order spends 290 to 335 ms in path searches for 1,521 units, and the
  frames after it 34 ms on average and up to 85 ms. With 400 units the order's frame takes
  19 to 34 ms. On ETOTAL an order to the 136 units a drag box over the whole view selects at frame 1,500 takes
  108 ms, 98 ms of it in path searches of infantry.
- **Recording the marks.** A draw with 1,521 units selected takes 12.7 ms against 3.2 ms with none: 7.5 ms to
  record about 20,000 pip blits (`draw.objects`) and 3 ms to fill their vertices (`present.upload`).
- **The action lines** cost 0.1 ms a draw (`draw.overlay`) for 1,521 lines. A plain sloped line has been one quad
  since 2026-12-17 ([PERFORMANCE.md](PERFORMANCE.md#action-lines-of-a-large-group-december-2026)).

### Interface changes that redrew the map

A request to redraw the whole screen (`Flag_To_Redraw(GS_REDRAW_ALL)`) also redraws the whole tile layer. Four
callers wanted only the interface drawn again: a shown chat message (`Chat_Show`), closing or sending the chat
line (`Message_Input`), the mission timer reaching zero (`LogicClass::AI`) and a change of who spies on a radar
(`BuildingClass::Update_Radar_Spied`). They now call `Flag_To_Redraw_Kept_Map`, which redraws the interface and
lets the map draw only what it flagged. `tests/autotest/hud-redraw-keeps-layer.txt` counts one layer redraw for
the chat message and one for the timer before, and none after.

### Open causes

- **Light changes.** A tint change, a light step the deferred fade cannot scale and the settled fade each redraw
  the layer. Stage 1 removes them at its step 5, when the light becomes a value the shader reads.
- **The shroud growing back** (SARCHE). Redrawing only the shrouded cells was tried before and left, because the
  full redraw also repairs dark stripes around alpha lights early in that mission
  ([PERFORMANCE.md](PERFORMANCE.md#open-after-this-round-6)).
- **A change of the visible map, a zoom step, a jump of the view.** These need the whole view drawn; only a faster
  whole draw helps, which is stage 1.
- **Other whole-screen requests** we did not convert: the spied radar's reveal (`HouseClass::Update_Spied_Radar`,
  which also uncovers map), the beacon text, the sidebar's activation and the modern panel's row change
  (`SidebarClass::Fit_Panel_To_Strip`). Each is rare; none showed in the four missions.
- **The vertex limit** is larger, not gone: a pass of more than about 77,000 blits still falls back. Instanced
  quads (stage 3) take one record of 72 bytes a blit in place of six vertices.

## A slower PC

We have no slow PC to test on. As a stand-in we limit the test game alone to a few processors with a processor
affinity mask (`AFF=<mask>` in `scratch-agent/gpu-draw-all/run.sh` sets `ProcessorAffinity` on our own
`OpenYRTest.exe` once it has started). Nothing else on the PC is changed.

ETOTAL as in the survey above, game frames 80 to 4,000, one run each on 2026-12-23. 24 or 25 other processes of
other tests ran during all three, on all processors, so the limited runs shared their few processors with them:

| Processors | Draws a second | Draw mean | 99th | 99.9th | Worst | Logic mean | Logic 99th | Frame interval mean | 99th |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| All 16 | 165 | 3.07 ms | 7.24 | 18.18 | 148.5 | 4.23 ms | 11.88 | 22.59 ms | 27.87 |
| 4 (mask 0x55) | 106 | 4.03 | 21.15 | 55.24 | 238.0 | 5.64 | 29.09 | 24.58 | 61.84 |
| 2 (mask 0x05) | 73 | 5.82 | 33.15 | 77.59 | 196.9 | 7.35 | 39.31 | 26.48 | 79.25 |

The game keeps its pace at a frame interval of 22.22 ms. With two processors it no longer does on average, and the
99th percentile of the draw is four to five times that of the unlimited run. The layer redraws, device loss and
map reveal on the stock map took 1.2 to 3.7 times as long with two processors (a reveal 248 ms against 204, a
light change 389 against 136, a device loss 1,269 against 338). The move order of 1,521 units took 349 ms of
logic against 335 ms, and its draws 16.8 ms against 15.3 ms: that run had nine other processes.

What the stand-in covers and what it does not:

- It shows what happens when the main thread shares a processor with the graphics driver's threads, the sound
  mixer, the path search threads and other programs. A PC with two or four cores has that.
- It does not make a processor slower. Each core keeps this processor's speed and its 96 MB cache. A processor
  with half the speed for one thread takes about twice every time in this note: a layer redraw of 85 to 190 ms
  becomes 170 to 380 ms, and the recording of a draw (1.2 ms here) 2.4 ms. Software drawing that copies large
  surfaces is likely to lose more than that on a PC with slower memory, which we cannot show.
- It does not change the graphics card. Every run used the GeForce RTX 4090.
- The other tests' load makes these runs worse than a quiet PC with as many cores would be. Read the table as
  the direction and rough size, and repeat it on a quiet PC before quoting a number.

### Weak graphics cards

Moving work to the GPU helps where the processor is the limit and can hurt on integrated graphics, which shares
memory and has a small fill rate. Per stage:

| Stage | Risk on integrated graphics | How to choose |
|---|---|---|
| 1, tile layer | Low once the layer targets are kept (step 3): a draw then fills only changed areas, as the upload does today. A full redraw fills the view a few times over, which is far less than 100 ms of software drawing. The light as a shader input adds a texture read to every pixel of the composite | On with `GpuRender` |
| 2, interface | None: fewer uploads, a few quads | On |
| 3, instanced quads | None: fewer bytes a blit | On |
| 4, effects as shaders | Low: one more pass over the view while an effect runs | On |
| 5, voxels on the GPU | High: drawing every voxel each draw costs fill rate and vertices where today a cached picture is one blit ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md)) | By measurement, below |
| 6, movies | None: one quad and three small textures | On |
| Memory | The 32 MB vertex buffers, layer targets and the tile store come out of main memory on shared graphics | A smaller vertex buffer when the adapter reports little dedicated memory |

For a stage that can be slower, the game should choose by measuring, with the key as the override: `auto` (the
default) turns the stage on, reads the GPU time of the map pass (`present.gputime`, which the frame already
records) over the first seconds of a match, and turns the stage off for the rest of the session when that time
passes a share of the frame budget; `yes` and `no` fix it. The choice must not move back and forth during a
match. `GpuRender=auto` could use the same rule for the whole map pass, so a PC whose GPU is slower than its
processor keeps the software renderer. None of this is built.

This PC also has the processor's integrated Radeon graphics. A run on that adapter would be a real weak-GPU test,
but it needs the adapter chosen for the game, which we did not do under the rule to run only the default renderer.

## Stages

Order: what causes the longest frames first, then what the processor pays in every draw, then the rest.

| Stage | What moves to the GPU | Removes | Key | Check |
|---|---|---|---|---|
| 0 (done) | Nothing: the slow sample log, the vertex room, interface-only redraws | A software fallback for large selections; four needless layer redraws | None | `gpu-mass-select.txt`, `gpu-mass-select-check.txt`, `hud-redraw-keeps-layer.txt`, the `PerfStat` unit test |
| 1 (steps 1 to 4 done) | The tile layer, in the five steps of the `gpu-terrain` design: ground tiles; the layer's shape blits; layer targets; the kept targets with the software layer stopped; shroud, fog and light as shader inputs | Full redraws of 70 to 190 ms, the layer, depth and alpha uploads, the deferred light fade | `GpuTerrain`, off | `layercheck` at steps 1 and 2 and `gpucheck` from step 3, with 0 pixels differing at each step; `drawevents` with no layer redraw for a light change at step 5 |
| 2 | The interface: `HudFramework` on by default, then documents or quads for the super weapon bar, the side counters and the frame graph, and textures for the radar, the build icons and the power bar | 0.25 ms a draw on ETOTAL, and the frame's key fill, copy, compare and widening | `HudFramework` | The interface tests in both styles; a draw with no frame upload |
| 3 | Marks and quads: health bars and pips as one instanced quad a bar, and every blit as an instance in place of six vertices | 7.5 ms a draw for a very large selection; the vertex limit | `GpuInstancedQuads`, off | `gpu-mass-select-check.txt` at 0 differing |
| 4 | Effects that force a software pass: the chronoshift effect as a shader and the screen shake as an offset of the map layer | The software pass and the whole-frame copies while they run | With the effect | `gpucheck` during the effect |
| 5 | Voxels by default: `GpuVoxels=yes` once it is no slower in the headline scene | Voxel pictures made by the processor | `GpuVoxels` | [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md) |
| 6 | Movies: the decoded YUV planes as textures, converted and scaled by a shader; loading, score and credits screens as documents or textured quads | Colour conversion and the stretch of every movie frame; whole-frame copies | `GpuMovies`, off | A frame dump of a movie compared with the software's |
| 7 | The emissive mask written only on the GPU (the depth test of line pixels is done) | The mask's memory; the software layer that stage 1 still draws for the mask | None | `gpucheck`, `maskcheck` |

### Stage 1 on this base

Steps 1 to 4 are in, behind `[Video] GpuTerrain`, which stays off: with it on the GPU keeps its own copy of the
layer, the map pass takes its base picture and its depth test from that copy, and the software leaves its layer
undrawn until something reads it. Step 5 is not started.

**How the layer is kept.** We did not rebuild the layer from the map on the GPU, as the `gpu-terrain` design did.
The background pass of `Tactical::Render` already knows what to draw and in what order, for a full redraw, a scroll
strip, a redrawn cell and a dirty rectangle alike, so `gpulayer.cpp` records what it draws and `gpumaplayer.cpp`
repeats the record in order into two kept targets:

- The record holds the clear of the depth, each scroll, each depth rectangle the pass wipes, each ground tile
  (`IsometricTileTypeClass::Draw_Tile`), each shape blit and plain blit into the layer (through the
  `Blit_Record_RLE` and `Blit_Record_Bit` hooks of `blit.h`), and a view
  change. A full redraw starts the record again.
- The colour target is RGBA16 with each channel of the 565 colour in its top bits, so that the halving a shadow
  does loses nothing however often it repeats. The depth target is D16 and holds the map's row depth. Both are
  rings, as the software layer and `DepthBuffer` are, so a scroll moves an origin and draws only the new strips.
- Tile pictures are kept in a store texture, and so are the whole shape frames and depth shapes that blits read
  (`GpuAtlasClass` in `gpuatlas.cpp`, which the object pass's atlas uses too). A recorded blit is then a few numbers
  and copies no pixels. A picture outside registered shape memory, or past the store's 64 MB, still goes up with the
  frame in a byte arena. An offset can pass 2^24, which a float cannot hold, so the shader gets it as a row and a
  column.
- Each quad is one 80 byte instance of a unit square (`vs_maplayer.sc`) in place of six vertices of 72 bytes.
- All kinds of blit share one blend state, the colour plus the colour below times the alpha the shader writes: a
  copy, a shadow that halves, and the 25, 50 and 75 percent blends. What the multiplication leaves below the lowest
  bit of a 565 channel never reaches that bit, so the result is the software's. The one exception is the 75 percent
  blend, which keeps three times a quarter that was rounded down first. It reads the colour under it from a copy of
  the target, made in a new bgfx view; 32 views are reserved, and blits that do not overlap share one. A full redraw
  is a handful of draw calls; as separate states it was over a thousand on a stock map at 1280x720.
- `Submit_Pass` in `gpumap.cpp` plays the record first, then asks `GpuMapLayer_Held` whether the targets hold the
  whole layer. If they do, the pass binds them in place of the depth and base stores and uploads neither. If not, it
  uploads both as before; what the software wrote meanwhile is still listed as written, so the upload is complete.
  `gpufallbacks` logs how many passes took each way.

This order differs from the plan's (light as a shader input second). A full redraw of the GPU layer costs the walk
over the map that makes the record and no drawing on the processor, so light, shroud and fog as shader inputs become
a later saving and not a condition for shortening the long frames.

**What the software does that the record repeats.** Three things were not what we expected:

- A zoom step does not redraw the layer. `DisplayClass::Set_View_Dimensions` copies the part of the picture the new
  view keeps into new layers and draws only the rest. The record holds this as a view change, and the GPU copies
  the kept part from the old targets into new ones.
- A jump of the view that lands inside the old view's reach is a scroll, not a redraw.
- A blit with a depth shape whose left edge is clipped does not step the shape over a see-through run that the clip
  cuts (`Skip_Leading_Pixels`), so the rest of that row reads the shape that many pixels to the left. Buildings are
  drawn as one slice a cell and then whole, so the slices leave such depths wherever the whole building does not
  draw nearer. The shader shifts such a row by the length kept for its first pixel (`GpuAtlas::Skips`).

**What ends the record.** The layer then counts as not held until the next full redraw, the passes read the uploads,
and `layercheck` writes `not compared`:

- A blit of a kind that has no description: a remapped depth copy (`BlitTransZRemapXlatZReadWrite` and its RLE form),
  the translucent kinds that test depth and do not write it, and the unlit RLE 25 and 75 percent kinds that write
  depth, which do not step the depth over a see-through run. None was drawn into the layer in any run below. A
  true-colour picture (`TrueColour_Draw`) has no colour indices and ends the record too.
- A drawing table that changes, or a view that changes twice, before a frame has taken the record. Both happen while
  a mission starts.
- A view change that keeps no picture, a record of more than 400,000 draws, a store or arena past the largest texture,
  and a blit into the object pass that writes depth (none seen).
- The first 30 map passes after the start or after a pass in software read the uploads as well, because the
  background pass still copies the layer into the frame then.

When the software's layer misses draws at that point, the same frame redraws it whole and so starts a new record.
Otherwise nothing asks for a full redraw, and the uploads stay in use until something else does.

**When the software leaves its layer undrawn.** `GpuDraw_Layer_Is_Gpus` in `gpudraw.cpp` says whether the pass being
planned reads the software's layer: it does in the first 30 passes, under `gpucheck` and `gpureplay`, and while the
emissive mask is kept with `GpuVoxels=yes` or its debug view, because only the software's blits make the layer's
mask. When it does not, and the GPU has taken a record of the whole layer (`_Taken` in `gpulayer.cpp`), each recorded
tile and blit is left out of the software's layer (`Left_To_Gpu`). The walk over the map, the shroud and the alpha
buffer stay on the processor, and so do the scrolls and the depth buffer's clears.

From the first draw left out, the software's layer is not whole. `Tactical::Make_Layer_Whole` redraws it before
anything reads it, and the log says what for (`GPU_LAYER frame N: the software's layer is made whole for ...`):

- *a frame that reads it*: the pass is planned as one in software, as for the chronoshift effect, or the record ended
  between frames. `GScreenClass::Render` then asks for a full redraw.
- *a record that ended*: it ended during the background pass, which redraws the layer once more.
- *a pass in software*: a pass the GPU was to draw fell back part way or at its end. The depth buffer keeps its scroll
  bias in this redraw, since the objects recorded so far were placed by it.
- *layercheck*: the step compares the whole software layer.

The GPU's copy stays as it is during such a redraw when it is still good (`GpuLayerWholeScope`). When the GPU loses its
targets after a pass was planned, `Submit_Pass` refuses the pass, the last picture stays on screen, and the next pass
is drawn in software. `gpufallbacks` logs how often the layer was made whole. When we are unsure whether something reads
the layer, we make it whole.

A layer drawn whole is not always the one the draws since the last redraw had left. On XMP29U2 up to 56 pixels of
colour and 9601 of depth differ after view jumps and zoom steps, and they differ the same way when the software draws
every step itself, so any full redraw shows it. `layerkeep 1` keeps the software drawing beside the GPU, which is how
`layercheck` still compares draw for draw.

**Checked.** `layercheck` reads both targets back and compares every pixel of colour and depth with the software
layer and `DepthBuffer`. `gpucheck` draws the recorded pass on the GPU and compares it with the software picture; its
line ends in `ground from the layer` when the pass read the targets.

- `layercheck` on XMP29U2, XMP22S8, XMP04T8, XMP18DU and XMP29MW (`gpu-layer-full.txt`, 26 comparisons each), on
  SARCHE (12) and ETOTAL (13) at 3840x2160, and on the translucent blits of `gpu-layer-blends.txt` (34): 0 pixels
  differing in colour and depth. The 75 percent blend shows in no scene we found, so we checked it once with a build
  that turned the 50 percent blits into it.
- `gpucheck` on XMP29U2 (`gpu-layer-drawn.txt`: reveal, jumps, scrolls, zoom steps, light changes, a lost device): 0
  pixels differing in all 1438 passes judged, 1428 of them drawn from the layer.
- `gpucheck` on ETOTAL and SARCHE is not at 0 with the key off either: the object pass rounds some pixels one step
  apart there, and ETOTAL has passes that differ by more. With the key on, the count, the size and the first
  differing pixel were the same as with it off in every pass both runs judged (383 and 500 frames).
- The window's picture with the key off and on is the same on XMP29U2 (20 pictures: jumps, a zoom step, light fades, a
  pass in software, a dropped record, a lost device, the chronoshift effect and `GpuVoxels=yes`). On SARCHE it differs
  in up to 28 pixels after a jump. Two cliff pieces of that map do not meet between the cells 68,98 and 70,98, and no
  tile covers the gap in any draw, a whole redraw included: each layer shows what it held there before. The key off
  shows such a leftover too.
- State hashes with the key on and off: the same 1500 lines over 6000 frames. A network match with the key on in
  one copy only stayed in sync over 6639 ticks. At step 4, 1501 equal lines and 6656 ticks.

A pass can go untaken, when two draws come before one present or while `gpucheck` still reads a pass back. The GPU
lights the draws by the alpha buffer as it is when it takes them, so if that buffer changes while draws wait, the
record ends (`GpuLayer_Alpha_Changes`). Without this one pixel of SARCHE differed.

Not checked: a lightning storm, fog of war, desert and lunar theatres, `RenderThread=yes`, and any other graphics card
than the one in the test PC.

**Cost with the key on.** 3840x2160 and `ZoomOutView=4K`, on a quiet PC,
`scratch-agent/gpu-tile-layer/redraw-bench.txt`. Draw and present together, in milliseconds, for the game frame with
the most drawing after each event.

| Scene | Draw | Key off | Key on | Key on, before step 4 |
|---|---|---:|---:|---:|
| SARCHE | Whole redraw (light change) | 108.1 | 41.6 | 87.5 |
| | View jump | 64.4 | 24.4 | 52.6 |
| | Reveal of the whole map | 537.0 | 434.1 | 530.0 |
| ETOTAL | Whole redraw | 92.2 | 35.1 | 73.9 |
| | View jump | 27.1 | 9.3 | |
| | Reveal | 91.6 | 27.4 | 69.3 |
| XMP04T8 | Whole redraw | 83.8 | 30.5 | 69.2 |
| | View jump | 63.5 | 20.3 | 50.0 |
| | Reveal | 133.5 | 66.0 | 110.0 |

Means of two runs each, interleaved with two of the build before step 4 with the key off, which gives the same times
within 3 ms. The last column comes from the runs made for step 3, which averaged the jumps. Presents under 3 ms are not logged, so the ETOTAL jump
with the key on leaves its present out. The software's layer was never made whole in these runs. What is left of a
whole redraw is mostly the walk over the map that makes the record, with the shroud and the alpha buffer: 22 of the 31 ms
of drawing on SARCHE. A pass in software after such a redraw pays for one whole software redraw first.

The key takes 22 MB of texture memory more on SARCHE (190.0 against 167.8 MB, measured at step 3).

**What reads the layer on the processor.** `P` reads pixels, `D` reads depths. Lines, waves, one pixel sparks and the
RING1 glow were in this list; their records now carry each pixel's depth and the shader tests it, with `GpuTerrain`
on or off (`gpu-line-depth.txt`). What is left finds the layer whole, or reads nothing while it is not:

| Reader | Where | Reads | When |
|---|---|---|---|
| Lines that write depth, and every line, wave, spark, glow and ion blast without a GPU pass | `dsurface.cpp`, `wave.cpp`, `particle.cpp`, `ringglow.cpp`, `ionblast.cpp` | P, D | A pass in software |
| Emissive mask of the layer | `RLE_Blit` in `blit.cpp`, through `Emissive_RLE_Row` | D | Each blit into the layer clears or sets the mask of the pixels it passes. A pass reads the mask with `GpuVoxels=yes` and Enhanced highlights, and the software then draws the layer always |
| Emissive mask of the object pass | `Apply_Mask_Shape` in `gpudraw.cpp` | D | While the GPU plane is not ready, and under `maskcheck`; only with `GpuVoxels=yes`, as above |
| A pass that falls back | `Finish_Render`, `Restore_Tiles`, `Read_Area`, `Read_Changes`, `Replay` and `Replay_Ion_Blast` in `gpudraw.cpp`, and the blitters behind `Bit_Blit` and `RLE_Blit` | P, D | The passes in software, the first 30 passes, and the chronoshift effect |
| Uploads while the layer is not held | `Upload_Ground_Stores` and `GpuMap_Preload_Base` in `gpumap.cpp` | P, D | See what ends the record; `Submit_Pass` refuses the pass when the layer is not whole |
| True-colour art | `TrueColour_Draw` in `truecolour.cpp` | P, D | Art drawn outside the palette. Into the layer it ends the record, so it needs a store and a draw of its own |
| Background copy into the frame | `Tactical::Render` (`DRAW_PASS_FULL` and an untaken `DRAW_PASS_BACKGROUND`), `Tactical::Blit_Tiles` in `tactical.cpp` | P | `GpuRender=no`, the first 30 passes |
| Scroll | `Scroll_Tile_Layer` and the copy in `Tactical::Render` in `tactical.cpp`, `DepthBuffer->Pan` | P, D | The software layer's own scroll, which still runs |
| Zoom step | `DisplayClass::Set_View_Dimensions` (`Fit_View_Buffer`) in `display.cpp`, `Reframe_Map_Surfaces` and `Allocate_Map_Surfaces` in `viewzoom.cpp` | P, D | Copies the kept part into new layers; the GPU copy does the same by itself |
| Ground kept under pulsing buildings | `Kept_Ground_Fill` and `Kept_Ground_Use` in `keptground.cpp` | P, D | Off while the key is on (`Can_Keep_Ground` in `tactical.cpp`) |
| Tile and shape blits into the layer | `IsometricTileTypeClass::Draw_Tile` in `isotype.cpp`, `Bit_Blit` and `RLE_Blit` | P, D | They test the depth they write; left out with the layer |
| The player's screenshot | `ScreenCaptureCommandClass`, from the visible and the map surfaces | P | On the key |
| Presenting a map the software drew | `Video_Set_Map_Layer` and the panel copy in `GScreenClass::Render` | P | A pass in software |
| Checks | `GpuDraw_Begin` and `GpuDraw_End` (`gpucheck`, `gpureplay`), `Copy_Expected` in `gpulayer.cpp` (`layercheck`), `Video_Note_Draw_Digest`, and the `shroudholes` step in `autotest.cpp` | P, D | In tests |

The player's screenshot saves the window as shown, so it reads no layer (`screenshot-key.txt`). `shroudholes` refuses to run
while the layer is not whole.

**Left.**

1. Step 5: light, tint, shroud and fog as shader inputs, so that a light change redraws nothing.
2. The emissive mask as a third target, so that `GpuVoxels=yes` with Enhanced highlights gains from step 4 as well.
3. The walk over the map that makes the record, which is what is left of a full redraw.

**bgfx dropped draws.** This work found that bgfx sizes its draw lists by the busiest of the last 120 frames, in
blocks of 1,024, and drops the draws of a frame that needs more than the current size. A frame with over a thousand
draw calls after a quiet stretch lost its last ones, for that frame only, whatever drew them. We now give bgfx a
fixed list of its largest size (65,535 draws), as it had before it sized them by use.

### Risks

- **Exactness.** While software and GPU pictures share the screen, one differing pixel shows as a seam. Each step
  of stage 1 holds `gpucheck` at 0.
- **Game state.** Drawing must change none. A stage is checked with `pacing-determinism.txt` hashes and a netsync
  run with its key off on one copy and on on the other.
- **The fallback gets slower.** Once the software layer is no longer kept up to date, a pass that falls back must
  first redraw it whole (70 to 190 ms). Fallbacks must be rare before `GpuTerrain` goes on by default: `gpufallbacks`
  in the mission sweeps must stay at 0.
- **Weak graphics cards.** See [A slower PC](#a-slower-pc).
- **Memory on the GPU.** The layer targets, the tile store and the 32 MB of transient vertices (bgfx keeps two
  such buffers) add to what a PC with shared graphics memory takes from main memory.
- **Lost device.** Every kept target must be remade after a device loss ([DEVICE_LOSS.md](DEVICE_LOSS.md)); the
  `devicelost` step is part of each stage's check.
- **Render thread.** Every bgfx call stays on the main thread and every upload is copied
  ([RENDER_THREAD.md](RENDER_THREAD.md)).

## Not checked

- Movies, loading screens, the score screen, the chronoshift effect and the screen shake have no times here.
- The screen shake with a map the GPU drew.
- No run was made on a slow processor or on integrated graphics; [A slower PC](#a-slower-pc) says what the
  stand-in covers.
- A zoom step and a falling bridge on the stock map, and the bridge and large-explosion cases in general: no
  window in our runs had one that showed as a slow draw.
- `RenderThread=yes`, `GpuRender=no` and `HudFramework=yes` were not timed.
- All times are single runs with other tests on the PC.
