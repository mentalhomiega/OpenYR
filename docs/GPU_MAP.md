# GPU map drawing

The GPU draws the map view's object pass in place of the software blitters. It is on by default
(`GpuRender=yes` in the `[Video]` section of `RA2MD.INI`) and works on Direct3D 11, in the modern and the classic
interface; on another renderer and in the map editor the pass is drawn in software. Set `GpuRender=no`, or turn it off on the Graphics
page of the settings, to draw in software everywhere.

## What exists

| Part | File | Role |
|---|---|---|
| Recorder | `code/gpudraw.cpp` | Records each draw of the object pass into the map view as a `GpuBlit`: blits from `RLE_Blit` and `Bit_Blit` (colour indices, depth values, translator, lighting remap and blend kind), solid fills, particle pixels, spot lights, the pixels of plain, depth-shaded, additive and antialiased lines (mind-control links, trails, electric bolts and lasers), the pixels sonic and magnetron waves shift, the pixels an ion blast's shockwave moves, and the RING1 glow. |
| GPU renderer | `code/gpumap.cpp` | Draws a recorded pass with the map shaders into a texture that the present shows in place of the software picture. |
| Shaders | `code/shaders/mapdraw/` | `vs_mapdraw.sc`, `fs_mapdraw.sc` (the pass), `fs_mapplane.sc` (the emissive plane of a pass that listed its writes), `fs_mapmask.sc` (the emissive mask of a pass with GPU voxels), `vs_mapclear.sc` with `fs_mapclear.sc` (emptying depth and stencil in the middle of a pass), and `vs_voxelscene.sc` and `vs_voxelface.sc` with `fs_voxelscene.sc` (voxel parts drawn straight into the pass as lines, cube outlines and faces, [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md)), each compiled into a `.bin.h` header. `mapcommon.sh`, `voxelwalk.sh` and `voxelshade.sh` hold the code those shaders share. |
| Voxel renderer | `code/gpumapvoxel.cpp` | Draws the voxel parts of a pass straight into it, at the place of their blits ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md)). |

Voxel objects that are blitted straight into the map view can be drawn on the GPU from their voxels with
`GpuVoxels`; [GPU_VOXELS.md](GPU_VOXELS.md) describes it. `RenderThread` moves the GPU's submission and the present to
their own thread; [RENDER_THREAD.md](RENDER_THREAD.md) describes it.

The terrain, buildings and trees that stand still are still drawn in software into the cached
tile layer. Each frame the GPU receives that picture, the depth buffer and, when a blit needs it,
the alpha buffer, then draws the objects over it. When the map view is drawn more than once before
a frame is presented, only the last pass goes to the GPU.

Neighbouring quads of a pass that share a blend state go out in one draw call. A pass first gathers the blits that
take the same program and state (`Gpu_Blit_Order` in `code/gpuorder.cpp`, key `GpuBlitGrouping`), because every
change of state starts a new draw call, and so does every change between a voxel part's draws and the quads; with
`GpuBlitGrouping=no` it draws its blits in the order they were recorded. Until 2026-12-13 only a pass with GPU voxel
parts gathered its blits ([PERFORMANCE.md](PERFORMANCE.md#draw-calls-of-a-pass-without-gpu-voxels)). Each blit joins the earliest run of its state that comes after every blit whose rectangle
it touches, so the picture is the one the recorded order gives. The rectangles are compared on a grid of 128 by 128
cells over the area, and two blits in one cell count as touching. A sonic wave, an ion blast's shockwave, a RING1 glow and a rippled
cloak show the picture under them, so no blit moves across one. A pass whose blits have the rectangles, states
and barriers of the pass before takes that pass's order without working it out again; the upload check works it out
all the same and logs `UPLOAD_CHECK DIFFERENCE kept blit order` when the two differ.

After 30 passes in a row that the GPU drew, the tile layer is no longer copied into the frame; the
GPU reads it from the tile layer directly. On Windows the GPU keeps a texture of the tile layer's
memory as it lies, and a scroll moves the layer's picture inside that memory without copying it, so
a scroll sends only the strips it brings into view ([Uploads](#uploads)). Elsewhere the layer is
copied on a scroll and compared whole. If a pass then
falls back to software, the copy resumes until the GPU has again drawn 30 passes in a row.

A pass falls back in one of two ways. A blit whose blitter has no description (`Blitter::Describe`) hands the pass
to the software where it stands (`Leave_Pass_To_Software` in `code/gpudraw.cpp`): the blits recorded so far are
drawn into the frame, the blit is drawn over them, and the software draws the rest of the pass, so the picture is
the software's. While a voxel part or composite is open the pass waits for its end. A pass that falls back at its
end, because the frame was locked outside a blit or the GPU refused it, draws its recorded blits over whatever was
written straight into the frame, and with the tile layer left to the GPU those straight writes are missing from
that one frame. The autotest step `gpurefuse` keeps translucent blits out of the record, and
`tests/autotest/gpu-fallback-order.txt` compares the picture of such a pass with the GPU's.

The twelve blends of the cloak ripple (`...ZReadWarp` in `code/blitblit.h` and `code/rlerle.h`), which an enemy
vehicle is drawn with in the last quarter of cloaking or decloaking, are described as the plain depth-tested blends.
`Bit_Blit` and `RLE_Blit` pass them no warp offset, so the two draw the same picture
(`tests/autotest/gpu-cloak-blits.txt`, `gpu-cloak-passes.txt`). Remove those descriptions when the warp is drawn.

The autotest steps `gpureplay` and `gpucheck` check the recorder and the GPU against the software
result; [AUTOTEST.md](AUTOTEST.md) documents them.

## Uploads

On Windows the tile layer, the depth buffer and the alpha buffer go to the GPU in parts, and nothing goes
up for a pass that wrote to none of them.

The tile layer's memory is twice the size of the largest picture it is made for, up to 16,384 rows; while
the view is zoomed, that is the largest view the zoom allows ([PERFORMANCE.md](PERFORMANCE.md#zoom-changes)).
A scroll moves the place where the picture starts in that memory (`DSurface::Scroll`), as the depth and alpha
buffers have always done, and the shader finds a pixel of each by row and column from that start. A zoom
change after the first on the same screen moves the start of all three the same way, so only the edges the
new view adds go up. When the picture reaches an end of the memory, the part that stays in view is copied
back to the middle and the whole layer goes up once. The GPU keeps a texture of the screen's tile layer and one of the
zoomed map's, made when the map surfaces are made, so a zoom step to or from zoom 1 makes no texture and sends only what
was written to the layer since a pass last read it. `OPENYR_NO_TILE_SCROLL=1` in the environment makes a
scroll copy the layer instead, which is how the two pictures were compared.

The background pass of the map view names each rectangle it draws into (`Tactical::Note_Layer_Writes`):
the whole view on a full redraw, the strips a scroll brings in, the cells flagged for redraw and the dirty
areas. The redraw of one cell (`Tactical::Draw_Tiles`) also draws the tiles of higher ground that hang over the
cell, clipped to the whole view, so each of those tiles names its own rectangle, with the rectangles of its extra
picture and its smudge (`Note_Cell_Draw`). The depth and alpha buffers name what their own pans, fills and updates write. A pass sends the
named rectangles, each once: one named again or lying inside another is left out. A memory page written
outside every named rectangle goes up as whole rows, so a draw that names nothing still reaches the GPU,
unless it shares a page of 4,096 bytes with a named rectangle. More than 512 rectangles named between two
passes count as the whole buffer.

The depth and alpha buffers find the written pages with a write watch that keeps a page steady
(`WriteWatch_Take` with `steady` and `bounded`): a page written before 16 passes in a row is no longer reset,
because the next write to a reset page is a page fault, and counts as written in every pass. An area redrawn in
every frame, such as the ground under a structure that pulses under the Iron Curtain, then costs no faults. A pass
that sends rows whole ends the steady state of their pages (`WriteWatch_Release`), so they are sent again only
when they are written again. That is one upload more than the page needed, which is why a page a moving picture
writes for a few passes does not turn steady. A pass that finds more than a quarter of a buffer's pages written, or more than 64
separate runs of them, resets all pages at once and turns none steady, so a scroll leaves no steady pages behind.
While no page is steady or one pass short of it, the watch is read and reset in one call, as before.
`tests/autotest/steady-redraw-uploads.txt` scrolls past two such structures under the upload check,
which writes `UPLOAD_CHECK steady pages: yes` at its end when it met a steady page.

The emissive mask under the map view goes to the GPU with `GpuVoxels` while the mask is kept
([EMISSIVE_MASK.md](EMISSIVE_MASK.md)). A pass compares it with the copy the GPU holds in tiles of 32 by 16 pixels
and sends only the tiles that changed.

A new draw into the tile layer, the depth buffer or the alpha buffer that is not clipped to one of those
rectangles must name its own (`DSurface::Note_Written`, `ZBuffer::Note_Written`, `ABuffer::Note_Written`);
otherwise the GPU can keep showing the old pixels beside a rectangle that was named.

The autotest step `uploadcheck` ([AUTOTEST.md](AUTOTEST.md)) and `OPENYR_UPLOAD_CHECK=1` in the environment
compare each upload with the buffer it came from and log an `UPLOAD_CHECK DIFFERENCE` line for an upload
that left a value out. `tests/autotest/tile-scroll-uploads.txt` scrolls a zoomed-out view in every
direction under the check, and `tests/autotest/tile-redraw-uploads.txt` uncovers shrouded cells below higher ground.

## Kept copies

The pass keeps copies of three kinds of table between passes: the translator tables of `ConvertClass`, the alpha
lighting remaps and the spot light shapes. `Kept_Tables_Changed()` (`code/keptcopy.h`) counts the changes to them, and
a pass compares a copy with its table only when the count has moved since the copy was last compared. A copy that
then differs is replaced as before.

Code that writes one of these tables in place or frees its memory must call `Kept_Tables_Changed()`; otherwise the
GPU keeps drawing with the old values. A table built in memory that was never freed needs no call. The callers today:

| Table | Calls `Kept_Tables_Changed()` |
|---|---|
| Translator tables | `ConvertClass::~ConvertClass`, `ConvertClass::Reinitialize_Hicolor_Tables`, `LightConvertClass::Apply_Tint` |
| Lighting remaps | `AlphaLightingRemapClass::~AlphaLightingRemapClass` |
| Spot light shapes | `SpotLightClass::One_Time`, `SpotLightClass::Clear_All` |

The pass also keeps the decoded frames of shape files in its atlas, each found by the address of its source. A frame
whose source lies in registered shape memory (`code/shapememory.h`) is taken as unchanged while that memory stays
registered (`GpuKeptFrames`): an archive cached in memory (`MixFileClass::Cache`) and a resident member of an archive are registered
until they are freed. An uncompressed frame in registered memory is kept in the atlas as well. A frame in any other
memory, such as a shape file loaded on its own with `Load_Alloc_Data`, is compared with its kept rows once per pass if
it is compressed and copied into the pass at every blit if it is not. Code that registers memory must retire it before
it frees or writes it (`Shape_Memory_Retire`).

The `uploadcheck` step and `OPENYR_UPLOAD_CHECK=1` compare every copy in every pass and log
`UPLOAD_CHECK DIFFERENCE kept <table> changed with no Kept_Tables_Changed call` for one that differs although the
count stands, and `UPLOAD_CHECK DIFFERENCE kept shape frame changed in registered shape memory` for a frame that differs
from its registered source. `tests/autotest/shape-frames-check.txt` runs a battle under the check. `OPENYR_TABLE_COMPARE=1` in the environment also compares every pass, which is how the pictures and
times with and without the count were compared.

## Draw keys

With `GpuKeptDraws=yes` (the default) a pass the GPU draws takes an object's draw from the pass before instead of
calling its `Draw_It` again, when both passes show the same game frame and nothing the draw reads has changed. That
happens when the game draws several pictures for each game frame, which it does with the frame limit on. With one
picture a game frame nothing is kept and nothing is compared. `code/drawkey.cpp` holds the keys and the draw key
check; `code/gpudraw.cpp` keeps and adds the draws.

**What is kept.** `Tactical::Draw_Objects` wraps each object's draws in a `GpuDrawObjectScope`: the body with what is
drawn under it, the indicators drawn over every body, and a building's attached pieces. Only the body of a soldier,
a vehicle, an animation or an animating terrain object is kept. When the body's draw ends, `Keep_Draw` copies what
the pass recorded for it: the blits, their pixels and depth shapes outside the atlas, the voxel parts, the emissive
plane writes and the click list entries (`Tactical::SelectableObjects`). A draw is not kept when it did anything
the copy does not hold:

- a line, fill, pixel run or spot light, which test the depth or alpha buffer when they are recorded;
- a draw the recorder could not record, or a lock of the target that no blit accounts for;
- a voxel composite left open, or a blit that shows a voxel part recorded before the draw began;
- an emissive write made at once (outside the area the GPU draws, under `maskcheck`, or after the pass stopped listing
  its writes).

A draw that does something a later pass cannot repeat from the list calls `GpuDraw_Note_Unkept()` and is not kept
either. The RING1 animation does: it queues its glow for the end of the pass, where `Ring_Glow_Flush` records it (`GpuDraw_Ring_Glow`).

**When it is used.** In the next pass the scope adds the kept draw, and `Draw_Objects` skips the object's
`Draw_Pre_Render` and `Render`, when all of these hold:

- the kept draw was made or added in the pass before, at the same game frame;
- the object's bytes are the same, except the members in `Ignored_Of`;
- the object's place on the screen is the same, with the blend back toward the frame before (`Render_Blend_Offset`);
- `View_Of` gives the same value: the view rectangle and zoom, a hash of the settings, the count of drawing table
  changes ([Kept copies](#kept-copies)), the player's house, the map editor flag, the frame-rate gate of detailed
  animations, and for a soldier or vehicle its three facings as drawn now (a turn is drawn part way back toward the
  frame before), whether the pointer rests on it and its talk bubble;
- `Placing_Of` gives the same value: the view's origin, the depth buffer's scroll offset (a draw of the whole view
  starts it again) and, for a vehicle with `GpuVoxelSubpixel`, the part of a pixel
  its voxels are moved by. A draw that fails only this test or the place test is counted as `gpu moved draws`
  ([PERFORMANCE.md](PERFORMANCE.md)): it is the kept draw at another place, and is drawn again all the same;
- the atlas has not been emptied since, and the pass lists its emissive writes as the pass before did.

Inside one game frame the game's own state stands still, so these are the values that can change between two
passes: what the player and the view do, the settings, and the clocks that do not count game frames. The adding
repeats the click list entries and clears `IsToDisplay`, as the draw does.

**Across game frames.** Nothing is kept from one game frame to the next yet. The draw key check measures a key that
would allow it: the object's bytes and `Outside_Of`, which gathers what the draws read outside the object. That is
the light and tints of its cells, shroud and fog of its place, the render coordinate and height (an attached
animation takes them from its owner), the ion storm level, and for technos the facings, `Visual_Character`, the
depth adjustment, hover, talk bubble, ally and pips flags, the locomotor's draw and shadow matrices and points, and
the game frame while a draw reads it (a bomb icon, a repair wrench, a harvester at work, a carried flag, a targeting
laser). Known inputs it does not hold: a vehicle's radio contact (the door of the building it leaves), a spawner's
docked count, cargo, and running timers such as the iron curtain tint. These must be added, or the objects in such
states left out, before a draw is kept across game frames.

**The checks.**

- `keptdrawcheck` records the scene four times and compares the kept draws with fresh ones; `tests/autotest/gpu-kept-draws.txt` and `gpu-kept-draws-software.txt` run it. [AUTOTEST.md](AUTOTEST.md) describes the step and its `GPU_KEPT` line.
- `drawkeycheck 1` turns the keeping off and compares each object's draw with its draw in the pass before; `tests/autotest/draw-key-check.txt` runs it. [AUTOTEST.md](AUTOTEST.md) describes the step, the environment variable and the `DRAW_KEY` lines.

**Measured** (2026-12-05, x64 Release, 3840x2160 map view at the furthest zoom).

The kept draws, with the frame limit on (45 game frames a second), `GpuKeptDraws=no` against `yes`:

| Scene | Draw, ms | Of which the object walk, ms | Draws a second | Draws kept a second |
|---|---:|---:|---:|---:|
| ETOTAL (Epsilon 22), `GpuVoxels=yes`, three runs each | 2.18 to 1.74 | 1.06 to 0.65 | 211 to 261 | 228,000 |
| ETOTAL, `GpuVoxels=no` | 2.25 to 1.78 | 1.11 to 0.68 | 212 to 259 | 220,000 |
| EMIGDAL (Epsilon 24) | 1.95 to 1.64 | 0.80 to 0.57 | 230 to 269 | 119,000 |
| Gedo `coop_paradoxPVP` | 3.74 to 3.93 | 1.55 to 1.66 | 59 to 57 | 0 |
| Stock large battle (XMP04T8) | 0.73 to 0.60 | 0.20 to 0.09 | 733 to 877 | 95,000 |

One run each unless said, with no other game running; the three ETOTAL runs gave 2.33, 2.14 and 2.08 ms without and
1.78, 1.71 and 1.72 ms with the kept draws. On the Gedo map the computer draws about 1.3 pictures a game frame, so
few passes repeat a game frame and nothing was kept in the measured window; the difference there is within the
spread of single runs.

The check, 31 to 49 `keptdrawcheck` steps a scene between frames 1,400 and 3,000 (the stock map from frame 600):

| Scene | Draws kept | Kept draws that differ | Click entries that differ |
|---|---:|---:|---:|
| ETOTAL (Epsilon 22) | 32,175 | 0 | 0 |
| EMIGDAL (Epsilon 24) | 22,577 | 0 | 0 |
| Gedo `coop_paradoxPVP` | 29,459 | 0 | 0 |
| Stock XMP29U2, three computer players | 3,488 | 0 | 0 |

On EMIGDAL and the Gedo map the passes differ as wholes in 660 and 688 blits and writes, in the frames and by about
the counts in which two passes with every draw made differ (638 and 654): some draw outside the kept kinds is not the
same from pass to pass at one game state. With `GpuVoxels=no`, 28 kept draws on EMIGDAL and 3 on the stock map differ
from the fresh draw in form: the first pass renders a vehicle and the later ones show the cached copy of that
picture. The replayed pictures of those frames have no differing pixel. A build that adds each kept blit one pixel
to the right reports 63 of 68 kept draws as differing.

The key across game frames, one draw a game frame (`drawkeycheck`, passes of frames 1,400 to 3,000):

| Scene | Objects visited a pass | With blits | Same blits and place as the pass before | Clean by key | Kinds differing |
|---|---:|---:|---:|---:|---:|
| ETOTAL (Epsilon 22) | 4,208 | 785 | 83.6% | 65.3% | 0 |
| EMIGDAL (Epsilon 24) | 3,915 | 696 | 56.1% | 25.2% | 0 |
| Gedo `coop_paradoxPVP` | 8,308 | 861 | 72.2% | 52.1% | 0 |
| Stock XMP29U2, three computer players | 820 | 67 | 93.4% | 81.0% | 0 |

So across game frames at most five drawn objects in six could skip their draw on the headline scene, and the key as
it stands finds two in three of them. Most visited objects record nothing because they are outside the view. The
members that change most often while the picture stays are the animation stage and its timer, the mission timer and
`StunDuration`; a narrower key would read the frame the draw shows in place of those bytes.

## Textures

A pass makes a texture when it first needs it. The scene target, which the presenter shows, and the emissive
mask target have the size of the pass's area. When voxel parts are drawn the scene target also has a depth and
stencil attachment and an RG8 voxel attachment of its size, which holds the highlight strength of the voxel each pixel
shows ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md)). The targets keep the exact size because
the presenter finds a pixel by its texture coordinate and a larger texture would round some pixels to other texels. They are
made again when the area changes, so a zoom step makes the scene target of its size. The shadow mask of
`ShadowStacking=no` is read by pixel position, so it is made for the largest area so far or the view `GpuMap_Reserve`
names, which the map surfaces ([PERFORMANCE.md](PERFORMANCE.md#zoom-changes)) set to the largest view the zoom limit
allows, and a pass uses its corner.
The readback and the snapshot exist only for `gpucheck` and for sonic waves, ion blast shockwaves, RING1 glows and rippled cloaks. The `gpumemory` autotest step
logs what is held and how many textures have been made ([AUTOTEST.md](AUTOTEST.md)).

## Light fades

Each cell's brightness goes into the colours the software draws, so a change of the ambient light would
redraw the whole tile layer at every step. While the GPU reads the tile layer in place, a step
leaves the layer alone (`code/layerfade.h`):

- The layer keeps the picture it drew at the light level the fade started from. Anything drawn into the
  layer during the fade, such as a strip a scroll brings in or a building that changes, is drawn with the
  lighting of that level, so the layer stays one consistent picture.
- For each pass the map view gets a plane of scales, one for each block of 4 by 4 pixels: the brightness
  the cell there has now divided by the brightness it had at the frozen level. The shader multiplies the
  base picture by it. Objects drawn over the layer take the current light as before.
- When the light has stayed at its target for 30 game frames the layer is redrawn once at the current
  light, and the picture is exact again. A redraw of the whole layer for any other reason does the same.
- A picture darkened to under half its light waits 450 game frames instead. A dip into darkness that lifts
  again within that time costs no redraw at all: the layer still holds the brighter picture, which is exact
  again when the light is back.
- The layer is also redrawn when the flat ground would have to be brightened to more than 1.5 times the
  frozen picture, since a dark picture scaled far up shows coarse steps. Darkening has no such limit.
- A picture lit past daylight is not kept: with an ambient light above 100 whose strongest tint channel comes
  to more than 110, as in a nuclear flash, bright ground is cut off at white, and scaling it down would show
  grey ground. Each step away from such a light redraws the layer.
- The plane of scales is filled again only when the view, a light level or 15 game frames have passed.

During the fade the terrain is therefore close to, but not exactly, what the software would draw: a cell's
scale is exact for its ground, the scale of a pixel near a cell's edge is blended with its neighbour's, and
colours the software clamps at full brightness scale from the clamped value. A frame the GPU cannot draw ends
the deferral with a full redraw. `OPENYR_NO_FADE_DEFER=1` in the environment turns the deferral off. A `windowshot` step with `asis`
([AUTOTEST.md](AUTOTEST.md)) shows the scaled picture; a plain one redraws the layer first.
`tests/autotest/ambient-fade-deferred.txt` runs two fades.

## Settings

All keys are in the `[Video]` section and are read at startup. The Graphics page of the settings has a
**Preset** choice (Classic, Enhanced, Smooth or Custom) that sets several of these keys and the interface style
together, and an **Advanced** fold, closed when the page opens, with one row for each key. The **Graphics card** group
sets `GpuRender` when the page is accepted, and the **Vehicles and aircraft** group sets `GpuVoxels`, `GpuVoxelSmooth`,
`GpuVoxelSubpixel` and `GpuVoxelScale`. The game writes every key in the table back to `RA2MD.INI`. The vehicle rows
are greyed out until **GPU rendering** is ticked.
[SETTINGS.md](SETTINGS.md#folds-and-presets) lists what each preset sets. The rows and keys are declared in
`code/optionsettings.cpp`; [SETTINGS.md](SETTINGS.md) describes it.

These GPU picture effect keys no longer exist: `SoftShadows`, `SoftShadowRadius`, `Shockwaves`, `Bloom`, `BloomStrength`,
`WaterRipples`, `WaterRippleStrength`, `CloudShadows`, `CloudShadowStrength`, `Weather` and `WeatherStrength`. A settings file that still holds them loads: the game ignores those keys and leaves their
lines in the file.

| Key | Default | Effect |
|---|---|---|
| `GpuRender` | `yes` | Draws the object pass on the GPU. A pass holding a draw the recorder does not support is drawn in software instead. |
| `ShadowStacking` | `yes` | `no` puts the shadows of the pass into one mask, so overlapping shadows darken the ground once; it also applies in software ([GPU_VOXELS.md](GPU_VOXELS.md#stacked-shadows)). |
| `GpuVoxels` | `no` | With `GpuRender`, vehicles, aircraft, their shadows, voxel animations and bullets are drawn from their voxels on the GPU, and vehicles and aircraft with no turret feed their highlights to HDR Enhanced. The Graphics page sets it. See [GPU_VOXELS.md](GPU_VOXELS.md). |
| `GpuVoxelSmooth` | `no` | With `GpuVoxels`, an object the GPU draws from its voxels turns to its exact facing instead of the nearest of 32. See [GPU_VOXELS.md](GPU_VOXELS.md). |
| `GpuVoxelScale` | `0` | With `GpuVoxels`, 1 to 4: draws the map pass at that many times the map's pixels, with each voxel as its cube, so voxel objects stay sharp in a zoomed map view. 0, shown as **Auto**, takes the scale from the zoom: the screen pixels a map pixel covers, rounded to the nearest whole number from 1 to 4. A very large map view draws at a lower scale (Limits). See [GPU_VOXELS.md](GPU_VOXELS.md). |
| `GpuVoxelSubpixel` | `no` | With `GpuVoxels`, moving objects are placed by screen pixels instead of map pixels while the view is zoomed in, so a slow move glides. It does nothing at `GpuVoxelScale` 1. |
| `GpuVoxelLayerDepth` | `Shared` | With `GpuVoxels`, `Shared` lets the layers of one object and its turret pieces hide each other by depth; `Ordered` draws them in the software's order, which the exact checks use. No row on the Graphics page. See [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md#depth). |
| `GpuVoxelCloak` | `Translucent` | With `GpuVoxels`, `Ripple` draws a cloaked voxel object with the ripple of the shader in place of plain translucency. No row on the Graphics page. See [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md#cloak-ripple). |
| `GpuVoxelVisibleSets` | `yes` | With `GpuVoxels`, a voxel object that keeps its angle is drawn from the voxels that show at that angle, with the same picture. No row on the Graphics page. See [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md). |
| `GpuVoxelCull` | `yes` | With `GpuVoxels`, a voxel object drawn at one target pixel a map pixel is drawn without the voxels that those in front of them cover, with the same picture. No row on the Graphics page. See [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md#an-exact-cull-done). |
| `GpuBlitGrouping` | `yes` | A pass draws the blits of one program and state together where the picture allows. No row on the Graphics page. |
| `GpuVoxelBatching` | `yes` | With `GpuVoxels`, voxel blits that follow each other in a pass share draw calls: objects together, and each shadow with shadows it does not overlap. The picture is the same. No row on the Graphics page. See [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md#shared-draws-for-voxel-blits-done). |
| `GpuKeptFrames` | `yes` | A pass takes a shape frame in registered memory from the atlas without comparing it with its source, compressed or not ([Kept copies](#kept-copies)). `no` compares each compressed frame once per pass and copies each uncompressed one into the pass. The picture is the same. No row on the Graphics page. |
| `GpuKeptDraws` | `yes` | A pass takes the body draw of a soldier, vehicle, animation or animating terrain object from the pass before while the game frame, the object, its place and the view are the same ([Draw keys](#draw-keys)). `no` draws every object in every pass. The picture is the same. No row on the Graphics page. |

## Limits

- The shaders exist for Direct3D 11 only. On other renderers `GpuRender` draws nothing on the GPU,
  and `gpucheck` logs one `GPU_DIFF unavailable` line.
- Copies through a translator match the software picture exactly. Darken and the 25%, 50% and 75%
  translucent kinds finish in the hardware blend in 8-bit colour. The software blends floor each
  halved or quartered term; the shader floors the source term and offsets the target term by its
  average flooring loss. In a 1,500-frame large battle at 1920x1080 this left about 180 pixels per
  pass differing from the software replay, almost all by one step in a 565 channel; the largest
  difference was 4 steps.
- Spot lights brighten in 8-bit colour on the GPU, so they can differ from the software result by
  one step.
- The record of a line, wave, spark or RING1 glow carries each pixel's depth, and the shader tests it
  as the software does. A fading trail and an antialiased laser blend in the hardware blend without the
  software's rounding. An antialiased laser blends each pixel from its own colour, while the software
  blends some pixels from their neighbour's. An additive laser glow that saturates a channel stops at
  white in that channel, while the software hands the excess to the other channels. This makes every difference
  above 3 steps of a 565 channel in our ETOTAL scene (up to 63): with a replay that stops at white as well, the
  largest is 3. A RING1 glow over a pixel that is one step off can leave it two steps off.
- A plain sloped line from `XSurface::Draw_Line`, such as the action line of a selected unit, is one
  solid fill drawn as a parallelogram one pixel deep (`GpuBlit::Slant`, `code/linestrip.h`), so it
  takes no room in the pixel arena however long it is. The parallelogram's corners are whole 1/256
  pixels and hold the centres of exactly the pixels the software line plots, so with a pass scale of 1
  the GPU draws the same pixels. A few pixels at each end lie outside it, about one for each 256 pixels
  of the line's length, and are recorded as line pixels. With a pass scale above 1 the parallelogram is drawn at the target's resolution, so its
  steps are one target pixel high. Horizontal, vertical and dashed lines are recorded as line pixels.
  `tests/autotest/gpu-action-lines.txt` compares the GPU's lines with the software's, and
  `tests/autotest/perf-mass-move-lines.txt` checks that 390 lines across a 3840x2160 view stay on the GPU.
- A sonic or magnetron wave lifts each shifted pixel from the picture as it stood before the wave.
  The software lifts some pixels from ones the wave has already shifted, so the ripple can differ by
  a pixel. Each wave, shockwave and glow draws in a view of its own, which first copies the part of the picture the
  blit reads. A pass with more than 128 of them is drawn in software; a wave wholly behind the ground counts too,
  since its depth is tested in the shader. `tests/autotest/gpu-many-waves.txt` compares twelve at once.
- An ion blast's shockwave (the ion cannon, the Psychic Dominator, and a warhead with `IonCannon.Ripple`) moves the
  same pixels as the software's, from the picture as it stood before the blast: each pixel the wave covers takes the
  colour of one a few rows below it, where the depth buffer is behind the wave (`IonBlastClass::Draw_It`). Each
  shockwave counts as a wave towards the 128 of a pass. `tests/autotest/ion-ripple-gpu.txt` compares the two pictures.
- A pass that would not fit the GPU's limits is drawn in software: more than 128 waves and shockwaves together, a map view, depth buffer or alpha
  buffer wider or taller than 16,384 pixels, an arena past the texture size, too many vertices for the frame, or more
  than 50,331,648 bytes of blit pixels outside the shape atlas or 16,777,216 bytes of depth shapes, whose offsets the
  shader reads as 32-bit floats. Such a float holds every whole number up to 16,777,216, which covers the atlas, and
  every multiple of four up to four times that, so the pictures of a pass start at multiples of four. If the GPU still cannot take the kept pass when the frame is presented, that frame
  shows the last GPU picture and the next pass is drawn in software.
- The map view's pixel count has no limit of its own, because the shader finds a pixel of the depth and alpha buffers
  by row and column. Zoomed fully out on a 3840x2160 screen, a 7546x4245 view (32 million pixels) is drawn on the GPU
  (times in [GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md), Performance budget), and `tests/autotest/gpu-map-zoomed-out.txt`
  checks that no such pass is drawn in software.
- At a voxel scale above 1, a pass whose picture at that scale would be wider or taller than 16,384 pixels or
  larger than 134,217,728 pixels (536.9 MB in RGBA8, a little over a 3840x2160 view at scale 4) is drawn at the
  largest scale within both limits, down to 1. Zoomed fully out at 3840x2160, scales 3 and 4 draw at 2.
- While the chronoshift screen effect runs, the pass is drawn in software, because the effect swirls a
  picture of the finished map view.
- The screen shake moves the GPU's map together with the frame, and nothing is drawn past the edge of the frame
  (`Video_Set_Layer_Shake`, `tests/autotest/gpu-map-shake.txt`).
- The classic interface at zoom 1 puts the map and the frame together at the frame's size and scales the result with the
  chosen filter (`Submit_Joined_Frame` in `code/bgfxbackend.cpp`, `tests/autotest/gpu-map-classic-uneven.txt`), so the
  picture looks as it does in software in a window of any size. The modern interface, a zoomed view and a pass scale above 1
  scale the map and the frame each on its own.
- At 3840x2160 the first 1,500 frames of the large battle benchmark drew 254 pictures per second
  with `GpuRender`, which is the benchmark's limit of 240 per second plus extra draws, and 175 in
  software. Each pass uploads only
  the parts of the base picture, the depth buffer and the alpha buffer that changed since the last
  drawn pass ([Uploads](#uploads)). Outside Windows the depth and alpha buffers cannot list the pages written to them,
  so those two go up whole every pass. With the frame rate uncapped (`FrameRateLimit=0`, `VSync=no`)
  the same benchmark drew about 507 pictures per second with `GpuRender` and 154 in software.
- On Windows the game watches the frame surface's written pages. The frame is split into 32 column
  blocks, and each row records the blocks written. A GPU pass refills the map layer key only in the
  blocks written since the last fill. Every picture copies to the visible surface only the blocks written
  since the last copy, and the presenter compares only the rows that hold them. The whole frame is copied
  every 120th picture, while the screen shakes or is zoomed, and after anything else has changed the
  visible surface. In alternating runs of the
  4K benchmark on a busy machine, this raised the rate from about 119 to 140 pictures per second.
- Cached voxel images, such as vehicle shadows and the hulls of vehicles without a turret, are decoded
  once into an atlas of up to 16 MB that the GPU keeps, and later passes refer to it instead of copying
  their pixels. The voxel images leave the atlas when the cached voxel images are cleared, and the atlas is emptied when it fills.
  The pass that fills it still reads the images the atlas holds and copies only the new ones into its arena; the
  atlas is emptied when the next pass begins (`tests/autotest/gpu-atlas-full.txt`). In four
  alternating pairs of the 4K benchmark it raised the rate from about 486 to about 508 pictures per second.
- Frames of shapes, such as infantry, animations and buildings, join the same atlas, including frames drawn with
  a depth shape. A frame is found by the address of its data. The atlas keeps a copy of the frame's compressed rows and
  compares them once per pass, so a frame whose memory was freed and reused for another shape is decoded again. The
  benchmark's atlas held about 400 images in 1.3 MB without filling. It cut the objects phase of a draw by about 0.07
  ms at 4K, from about 0.38 ms to 0.31 ms, and the picture rate stayed within the run-to-run spread.
- The shapes of the spot lights join the atlas whole, 32,768 bytes each, and a light's blit reads the part of its
  shape the view shows. On the Mental Omega mission ETOTAL, whole shapes would add about 420 KB for 13 lights to the pixels each
  pass copied and sent ([PERFORMANCE.md](PERFORMANCE.md#what-a-pass-sends)).
- The translators and lighting remaps of the blits are stacked into two textures that are kept from pass to pass. A pass
  sends a stack only when it gained a table. A table whose entries changed empties both stacks, which then take the
  tables of that pass. The stacks also start again past 65,536 rows. A texture holds 16 rows beside each other, since a
  view lit in hundreds of colours needs more rows than the 16,384 a texture can be high
  (`tests/autotest/gpu-many-light-colours.txt`).
- A kept light shape, translator or lighting remap is compared with its source only after one of them has changed
  ([Kept copies](#kept-copies)).
- The modern build panel's background stays translucent at `SidebarOpacity` over the GPU map. Where the
  frame holds the map layer key, the panel writes one of two tint keys, and the presenter blends the
  panel's fill or well colour over the map there. The result is within 8 of 255 per channel of the
  software picture.

## Rebuilding the shaders

The `.bin.h` files are checked in, so a normal build does not need `shaderc`. After editing a `.sc`
file, rebuild its header from the repository root with a `shaderc` built from
`thirdparty/bgfx.cmake`, for example:

```bash
shaderc -f code/shaders/mapdraw/fs_mapdraw.sc -o fs_mapdraw.bin --type fragment --platform windows -p s_5_0 -O 3 --varyingdef code/shaders/mapdraw/varying.def.sc -i thirdparty/bgfx.cmake/bgfx/src
```

Use `--type vertex` for the `vs_` files. After editing `mapcommon.sh`, `voxelwalk.sh` or `voxelshade.sh` (which `voxelwalk.sh` includes), rebuild every shader that
includes it. Then write each `.bin` into its header as a
`static const uint8_t <name>_dxbc[]` array, keeping the comment line at the top. `shaderc` rejects
the `vs_5_0` and `ps_5_0` profile names; use `s_5_0` for both.

A fragment shader must declare the same `$input` list as its vertex shader outputs (`vs_mapdraw.sc` for most of them), even inputs
it does not read. bgfx refuses to build a program whose fragment inputs differ, and the effect that
uses it then draws nothing.
