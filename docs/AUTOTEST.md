# Unattended test runs

`-AUTOTEST=<script>` runs a game that tests itself. The window stays hidden, the game behaves as
though it has the focus, and it ignores the real mouse and keyboard: the cursor rests at (200, 200)
with no button pressed, and it is never captured, confined or moved. A crash saves its report
without showing the crash dialog, and so does a failed assertion of a Debug build. A test can therefore run while someone uses the computer.

Combine it with `-SPAWN` to start a skirmish straight away. `scripts/run_autotest.ps1`, in the OpenYR tools repository (the workspace that hosts this one), writes a muted settings file and a `SPAWN.INI`, then starts
the game this way.

`-AUTOTEST-UNCAPPED` removes the frame limit from a skirmish or campaign run, so the game plays as fast as the machine
allows. Each tick does the same work, but anything that reads the clock differs: frames counted per second, the
scenario's elapsed timer (which the state checksum and the par-time rank use), and menu waits given in milliseconds.
`-AUTOTEST-STOP-AFTER-STEPS` ends the run on the first game frame after the script's last step, once no `ui` step is
left, and logs `AUTOTEST steps done`. `run_autotest.ps1` passes them as `-Uncapped` and `-StopAfterSteps`.

## The runner

`scripts/run_autotest.ps1` takes these options. Only `-Script` is required.

| Option | Effect |
| --- | --- |
| `-Script <path>` | The script to play. |
| `-Build <name>` | The build to run, `src`, `modern`, `cloud`, `cloudref`, `port`, `port64` or `agent<N>`, taken from `build-<name>` in the workspace. The default is `src`. |
| `-Seconds <n>` | Stops the game after that many seconds. The default is 120. |
| `-Filter <regex>` | The log lines to print. The default is `AUTOTEST|Exception|defeated`. |
| `-ShotDir <folder>` | Copies the screenshots the run took into that folder. |
| `-Map <name>` | The map. The default is `XMP29U2.MAP`. |
| `-AIPlayers <n>`, `-AICountries <list>` | The number of computer players (default 1) and their countries. |
| `-Country <index>` | The player's country. See [Choosing the player's country](#choosing-the-players-country). |
| `-Campaign`, `-Difficulty <0-2>` | Play `-Map` as a campaign mission, and set its difficulty. See [Campaign missions](#campaign-missions). |
| `-Menus`, `-MenuStyle Modern\|Classic` | Start at the main menu, for scripts made of `ui` steps, in that menu style. |
| `-ShortGame` | Plays a short game, where a player without buildings loses. |
| `-Settings <text>` | Appends its entries to the settings file. A `[Settings]` section goes into `SPAWN.INI` instead. |
| `-SpawnIni <path>` | Uses that launch file as it is. |
| `-Mods <list>` | Passes each mod, a folder path or a name in `game\Mods`, as `-MOD=`. Separate several with commas. |
| `-Width <n>`, `-Height <n>` | The frame size. The default is 640x480. |
| `-WindowWidth <n>`, `-WindowHeight <n>` | The hidden window's size, apart from the frame. 0 uses the frame's size. |
| `-RenderFrameRate <n>` | Writes `RenderFrameRate` to the settings file. |
| `-Uncapped`, `-StopAfterSteps` | Play without the frame limit, and end the run after the script's last step. |
| `-AgentBridge <name>` | Opens the agent bridge on the named pipe `<name>`, so a program can play the match step by step. Give it an empty `-Script`. See [PLAYTEST.md](PLAYTEST.md). |
| `-DataDir <folder>` | The game data folder. The default is `game` in the workspace. |
| `-InstallDir <folder>` | Runs the copy that `OpenYR-Setup.exe` installed in that folder, with its own `OPENTS.INI` and `user\` folder. |

## The script

Each line is `<frame> <command> [arguments]`. Blank lines and lines starting with `;` are ignored.
A command runs once the game frame reaches its frame, in file order.

| Command | Effect |
| --- | --- |
| `command <Name>` | Runs a registered command, such as `CenterBase`, `DeployObject` or `ScreenCapture`. The menu scripts have a `ui command <Name>` step that does the same on a clock instead of a frame, so it still runs while a replay is paused |
| `hotkey <key>` | Writes the name of the command that key is bound to, or `none`. A letter or a single digit is read as that character; any other number is a virtual-key code, plus 256 for Shift, 512 for Control and 1024 for Alt |
| `skiprender <0\|1>` | `1` runs the game frames without drawing them, `0` draws them again |
| `chrono <frames>` | Starts the chronoshift screen effect for that many frames per swirl, as the Chrono Screen Effect trigger action does |
| `select <TypeID>` | Selects every object of that type the player controls: the player's house, and any house the map marks `PlayerControl=yes` |
| `selectadd <TypeID>` | Adds the player's objects of that type, structures included, to the selection, as a shift-click would |
| `selectany <TypeID> [x y]` | Adds every object of that type to the selection, or only the one on that cell, whoever owns it, as a click on a visible enemy does. It writes `selectany <type> of <house> at x,y: selected <0/1>` for each; an object the player has not discovered refuses |
| `selectowners [x y radius]` | Counts the living vehicles and infantry (those within the radius of a cell, when one is given) by owner house, its start waypoint, whether it is human, player controlled and the local player's, whether the object has entered the playfield and whether `Select()` took it, as `selectowners owner .. control .. selected .. count n`, after a `selectowners frame` line with the input lock. A click or drag selects only objects with `control 1`; the step clears the selection afterwards |
| `psychic <TypeID>` | For each foot object of that type, whoever owns it, writes `psychic <type> of <house> at x,y: seen <0/1> target <0/1> destination <0/1> queued <n>`: whether the player's working psychic detectors cover what it is ordered to attack or go to, so that its order line is drawn |
| `psychiclines` | Writes `psychiclines <n>`: the number of enemy order lines the last draw showed because the player's psychic detectors cover them |
| `loadgems <TypeID>` | Puts a quarter of its capacity in gems, the second kind of Tiberium, into each of the player's objects of that type. It logs how much each holds |
| `produce <TypeID>` | Starts building that type, as a click on its cameo does. A type the house may not build has no cameo, so it is logged and not started |
| `produceai <TypeID> x y` | Starts building that type in the structure on that cell, as `BuildingClass::Factory_AI` starts a computer house's production. The structure's own factory then holds the object, so a spied factory has a cameo to show. A structure already producing is left alone; the log says `started` or `refused`. Changes this copy only |
| `place <TypeID>` | Places the finished structure on the first legal cell found around the player's construction yard, or with none around a structure that has `BaseNormal` or `IsBase` set (a mission's placement-only dummy); a finished vehicle, aircraft or infantryman is released from its factory as the sidebar does |
| `placeat <TypeID> x y` | Places the finished structure on that cell through the same placement event as `place`, and writes `queued` or `not legal` for the cell |
| `grantunit <TypeID> x y` | Like `spawn`, but the object belongs to the player, so `move` and `strike` order it |
| `chargeai <SuperWeaponTypeID> <percent>` | Sets the charge of the first computer house's super weapon that has a construction yard, as a SetSuperCharge trigger action does (`SuperClass::Set_Charge`). The log gets `ready` and `suspended` |
| `grant <SuperWeaponTypeID>` | Gives the player that superweapon, fully charged, and logs whether it is ready |
| `grantai <SuperWeaponTypeID>` | Gives the first computer house with a construction yard that superweapon, fully charged |
| `hudtexts` | Writes the texts of the HUD documents on show; see below |
| `hudclasses <id> [id ...]` | Writes `hudclass <id> [<classes>]` for each element with that id in the documents on show, its classes sorted by name, or `hudclass <id> missing`. While a script runs, the modern build panel also writes `hudcue <cue> <value>` each time one of its status cues changes (`nofunds`, `power-pulse`, `credits-pulse`, `power-flash`, `power-steady`, `credits-steady`, and `trend` as -1, 0 or 1; [INGAME_UI.md](INGAME_UI.md#status-cues)) |
| `hudfont <id> [id ...]` | Writes `hudfont <id> family <family> weight <weight> size <pixels> text at <x> in box <x>,<y> <w>x<h>` for each element with that id in the documents on show, or `hudfont <id> missing`: the font of its text (of its `.line` child when it has one), how far right of the element's left edge the text starts, and the element's box, all in window pixels. The `hud-look-720`, `hud-look-1080` and `hud-look-2160` scripts pin the readouts' font with it |
| `commandbuttons` | Writes each button the command bar shows, left to right, as `commandbuttons <Name> <x>,<y> <w>x<h> enabled\|disabled` in frame pixels, then `commandbuttons <count>`. The boxes are the gadgets' with `HudFramework=no` and the document's with it on. A classic strip moved or scaled by its settings gives the boxes where the screen shows the buttons |
| `tooltip [<x> <y> \| <part>]` | Brings up the tooltip of the region at that window pixel, or at the centre of a `panelparts` part or of a command bar button (`command-<Name>`, such as `command-Guard`), as a rested pointer does, and logs `tooltip <x>,<y> id <gadget> region <x,y WxH> text '<text>' box <x,y WxH>` (the label is the part's name for a part), with the box the game placed it in, in frame pixels where the screen shows it (a moved or scaled sidebar, build panel or classic command strip carries its tooltip; the region is where the gadget lays it out), and a bar for each line break in the text. It logs `none` where no tooltip region lies. The tooltip stays up until a `tooltip` step without an argument takes it down and logs `tooltip cleared`. With `HudFramework=yes` the `hudtexts` step lists the tooltip's document and its text |
| `commanddisable <Name> <0\|1>` | Disables (1) or enables (0) the command bar button with that `ButtonList` name, as the gadget does, and logs `commanddisable <Name> <flag> set`, or `unknown` for a name no button has. The bar's `commandbutton` click on a disabled button does nothing |
| `hudlayout` | Writes every element of the HUD element table as `hudlayout <name> <kind> <x>,<y> <w>x<h>` in frame pixels, with ` opacity <percent>` and ` hidden` when its settings say so, or `hudlayout <name> <kind> <place>` for an element the layout has no rectangle for (`absent`, `own`, `world`, `pointer`, `screen`). A first line gives the frame size, the interface style and the cameo rows ([INGAME_UI.md](INGAME_UI.md#hud-framework)) |
| `hudart` | Writes the classic panel art for the player's side ([INGAME_UI.md](INGAME_UI.md#classic-panel-art)): `hudart side <n> archive SIDEC<nn> setting <Modern or Classic> shown <0 or 1>`, a `hudart piece` line for each piece with its shape, frame, part and fit (or `missing, code-drawn`), a `hudart fallback` line for each piece that stays code-drawn, and `hudart panel <w>x<h> frame <0 or 1> wells <0 or 1>` and `hudart bar <w>x<h>` for what the pictures cover. |
| `hudpreview <setting> <value>` | Previews a HUD element setting named as its section and key, such as `HudTimers.OffsetX`, as a settings screen does; 0 and 1 for `Visible` |
| `hudrevert` | Reverts every previewed setting, as Cancel on a settings screen does |
| `panelparts` | Writes each part of the modern build panel a click can land on as `panelpart <part> <x>,<y> <w>x<h>` in frame pixels where the screen shows it, with ` disabled` for a disabled gadget. The parts are `beacon`, `sell`, `power`, `repair`, `options`, `up` and `down` (the shown strip's scroll buttons), `radar`, `tab0` to `tab3` and `cameo0` onwards (the slots the panel shows), and `players` while the panel shows that button |
| `panelframes` | Writes each frame the modern build panel is drawn with, in drawing order, as `panelframe <part> <x>,<y> <w>x<h>` in frame pixels, with ` hidden` for a hidden part. `<part>` is `panel` for a frame round the parts left in the panel, or the name of a part shown on its own with `HudSeparateParts=yes` ([INGAME_UI.md](INGAME_UI.md#moving-the-panels-parts)). With every part in the panel the one frame is the panel's box |
| `message <ticks> <text>` | Adds a message to the list at the top left of the map, in the player's color, for that many ticks. It is how an EVA or trigger text gets there |
| `messageedit [caret] <prefix>` | Opens the chat line with the prefix, as the chat key does; `wintype` then types into it. A chat line has no caret character, and `caret` gives this one an underscore. `messageclose` closes it |
| `messagelines` | Writes each line of the message list from the top, the line being typed first, as `messageline <n> "<text>" scheme <name> edit <0\|1>`, then `messagelines <count>`. Both drawing paths show this list |
| `timerlines` | Writes each line of the timer list the screen shows, lowest first, as `timerline <n> "<text>" scheme <name>`, then `timerlines <count>`. Both drawing paths show this list |
| `timers` | Writes each present `ShowTimer=yes` super weapon of every house as `timer <type> of <country> player <0/1> ally <0/1> seen <0/1>`; `seen` tells whether the player sees its countdown under `SW.TimerVisibility` |
| `nukeflash` | Writes `nukeflash frame <n> in <0/1> out <0/1>`: whether the map-wide nuclear flash is fading in or fading out |
| `aimcell <offensive\|defensive\|clear> x y` | Sets the first computer house's offensive or defensive super weapon cell, as trigger actions 135 and 140 do, or clears both, and writes both cells |
| `aimpick <SuperWeaponTypeID>` | Writes whether the first computer house would fire that super weapon by its `SW.AITargeting` rules now (`fire <0/1>`) and the cell it would aim at. The choice may draw from the random number generator |
| `aimattacked` | Marks the first computer house as attacked at this frame (`LATime`), as a hit on one of its buildings does, and writes the frame |
| `skipids <count>` | Takes `count` object identifiers on this copy alone, as that many objects made and freed would. At frame 0 it starts a network match with copies that differ ([NETCODE.md](NETCODE.md#starting-state)); `tests/netsync/start-state-side-b.txt` uses it |
| `ordercount <count>` | At frame 0 of a network match, starts every player's count of sent orders at `count`, so a short test passes the 16-bit count's limit ([NETCODE.md](NETCODE.md#frame-advance)). Every copy needs the same line; `tests/netsync/order-count-side-a.txt` uses it |
| `loseorders <house>` | Forgets the orders of the house with that index that are scheduled for later frames, on this copy alone, as if they had not arrived. `tests/netsync/desync-continue-side-b.txt` uses it |
| `desynccontinue` | From then on the out-of-sync window chooses Continue by itself three seconds after it opens, on the copy that decides |
| `desynctest` | This copy's next sync check gives a wrong value, as `-DESYNCTEST=` does, so the players fall out of sync. The game state does not change. `tests/autotest/lan-timed-saves-guest.txt` uses it |
| `houseunit <TypeID>@<House> x y` | Like `spawn`, but the object belongs to the named house, on Guard. `<House>` is a spawn name such as `Spawn2` (an underscore stands for a space), or `#<n>` for the house at position `n` in the house list, which reaches a computer house with no spawn name. The log says `no such house` or `no such type` when a name does not resolve |
| `airraid <TypeID>@<House> <count>` | that many objects of a flying type, owned by the house as `houseunit` names it, appear over the house's start and go hunting, as the attack of a player who masses aircraft |
| `exactvoxelcheck <0\|1>` | `1` makes each draw that uses a kept picture of a body without a cache key render the body again, and logs an `EXACT VOXEL CHECK DIFFERENCE` line when the two differ ([PERFORMANCE.md](PERFORMANCE.md#kept-pictures-of-uncached-voxel-types)). `0` stops. `OPENYR_EXACT_VOXEL_CHECK=1` in the environment turns the check on from the start |
| `exactvoxels` | Logs whether such a picture is kept now, whether a draw has used one since the game started, and how many comparisons failed |
| `keptgroundcheck <0\|1>` | `1` makes the tile layer draw the ground under a building that is redrawn every frame in full, compare it with the copy it would have used, and log a `KEPT GROUND CHECK DIFFERENCE` line when the two differ ([PERFORMANCE.md](PERFORMANCE.md#the-ground-under-a-building-redrawn-every-frame)). `0` stops. `OPENYR_KEPT_GROUND_CHECK=1` in the environment turns the check on from the start |
| `keptground` | Logs whether such a copy has been used since the game started, and how many comparisons failed |
| `heldmessagescheck <0\|1>` | `1` prints the message list over itself in the frames that leave it in place, and logs a `HELD MESSAGES CHECK DIFFERENCE` line when a pixel of the map view changes ([PERFORMANCE.md](PERFORMANCE.md#the-message-list-is-left-in-place)). `0` stops. `OPENYR_HELD_MESSAGES_CHECK=1` in the environment turns the check on from the start |
| `heldmessages` | Logs whether the list has been left in place since the game started, and how many comparisons failed |
| `drawdigest <0\|1\|2>` | `1` logs one `DRAW_DIGEST` line each time the map view is drawn, with the game frame, the draw index and a hash of the map view. `2` logs a draw only when its game frame or hash differs from the line before. `0` stops the lines. See [Comparing map draws](#comparing-map-draws) |
| `drawprobe <0\|1>` | `1` starts counting what draws into the map view during its object pass; `0` logs the counts and stops. See [Listing map draws](#listing-map-draws) |
| `gpureplay <0\|1>` | `1` records each blit of the map view's object pass, replays the record over the picture the pass started from, and logs a `GPU_REPLAY` line per pass: the game frame, the blits recorded, the draws the record cannot hold (other blitter kinds and other writes such as particle pixels), the pixels where the replay differs from the real picture, and the first such pixel. `0` stops |
| `uploadcheck <0\|1>` | `1` starts checking each upload of the tile layer, the depth buffer and the alpha buffer to the GPU map pass against the buffer it came from, and logs an `UPLOAD_CHECK DIFFERENCE` line with the store, row and column of the first value an upload left out. It also compares every kept light shape, translator and lighting remap with its table in every pass and logs an `UPLOAD_CHECK DIFFERENCE kept` line for one that changed unannounced ([GPU_MAP.md](GPU_MAP.md#kept-copies)). `0` stops and logs the number of such uploads and copies and whether any upload sent only the rectangles the map drew, then `UPLOAD_CHECK steady pages: yes` when a page was kept steady ([GPU_MAP.md](GPU_MAP.md)) |
| `maskprobe <0\|1\|2>` | `1` keeps the emissive mask target without HDR output and shows it as the picture, over the menus and overlays, so `windowdark` reads the final mask in its red channel (a third of the mask value in the mean). `2` also draws a mask of 255 over the whole window first, as a scene lit everywhere, so the result does not depend on what the scene draws. A pixel under a menu then reads 0 ([EMISSIVE_MASK.md](EMISSIVE_MASK.md#overlays-after-the-frame)). It needs `EmissiveDebugView=yes` for the emissive planes and Direct3D 11. `0` stops |
| `maskcheck <0\|1>` | `1` checks the emissive plane writes that a pass the GPU draws lists instead of making ([EMISSIVE_MASK.md](EMISSIVE_MASK.md#writes-of-a-pass-the-gpu-draws)). Each write is then also made at once, and each such pass logs a `MASK_LIST` line: the game frame, the writes listed (shapes, fills, copied values and voxel pictures, with the bytes of the values), and the pixels of the map view where the listed writes, made over the plane as the pass found it, differ from the plane that took each write at once. When the GPU builds the plane from the list (with `GpuVoxels` while the mask is kept, or with `Bloom`), a `MASK_PLANE` line compares the plane it built with the plane that took each write at once; a pass is skipped while the previous one is still being read back. Direct3D 11 only. `0` stops |
| `gpucheck <0\|1>` | `1` records each object pass of the map view as `gpureplay` does, draws the record on the GPU over the picture the pass started from, reads the result back, and logs a `GPU_DIFF` line: the game frame, the blits, the pixels compared, the pixels that differ, the largest difference in one 565 channel, and the first differing pixel relative to the map view. With `GpuVoxels=yes` (and `GpuRender=no`, so the software draws the pass), the GPU draws the voxel objects of the pass as well, so the `GPU_DIFF` line covers them ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md)). With the emissive mask on as well, a `GPU_MASK` line per pass compares the highlight strengths with the software's mask. Direct3D 11 only; a pass is skipped while the previous one is still being read back. `0` stops |
| `gpurefuse <0\|1>` | `1` keeps translucent blits out of the record of a pass the GPU draws, as a blit whose blitter has no description is kept out, so each such pass is handed to the software where the blit stands ([GPU_MAP.md](GPU_MAP.md#what-exists)). `0` stops and logs `GPU_REFUSE passes handed to the software yes` when any pass was |
| `gpushadowcount` | With `GpuRender=yes`, reads back the next pass the GPU draws and logs one `GPU_VOXEL_SHADOW` line: the voxel shadow blits in the pass, the pixels of their rectangles, how many of those show the ground at half brightness, and how many under only one shadow show it darkened two or three times ([GPU_VOXELS.md](GPU_VOXELS.md)). A run that ends within a few frames of the step can stop before the line is written |
| `gpudrawcount` | Logs one `GPU_DRAWS` line for the map pass the GPU drew last: its blits, the draw calls their quads took, the voxel layers drawn, how many of those came from a visible set and how many were drawn without their hidden voxels (`culled`), the draw calls of the voxel layers and their vertices ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md)). With `GpuVoxelVisibleSets=no` no layer comes from a set, and with `GpuBlitGrouping=no` the quads take more draw calls |
| `gpuatlas <bytes>` | Limits the atlas of the map pass ([GPU_MAP.md](GPU_MAP.md#limits)) to that many bytes, or gives it its full size back with `0`, and empties it at the next pass. A small limit makes every pass fill the atlas, which a scene does on its own only with several megabytes of pictures in view. |
| `gpuarena` | Logs one `GPU_ARENA` line for the map pass recorded last: its image and shadow blits, how many of them read their picture from the atlas, the bytes of the pass's pixel arena and of the atlas, and whether the atlas filled during the pass (`full 1`). |
| `gpufallbacks` | Logs `GPU_FALLBACKS <n>`: the map passes drawn in software since the step was last run, followed by the count of each reason when there are any (`GPU_FALLBACKS 60: transient vertices 60`). The reasons are those of the `GPU_RENDER` line ([PERFORMANCE.md](PERFORMANCE.md#gpu-pass-fallbacks)). With `GpuTerrain=yes`, a second line `GPU_LAYER passes from the layer <n>, from uploads <n>` counts the map passes that read the ground from the GPU's own copy and those that did not, and a third `GPU_LAYER software layer made whole <n> times` counts the redraws of the software's layer for something that reads it |
| `gpucullcheck` | Logs one `GPU_CULL` line for the map pass the GPU drew last: its voxel object layers, how many of them were drawn without their hidden voxels, the voxels of those layers and how many of them were drawn, and `differing`, the layers whose culled picture is not the picture of all their voxels. The step draws both pictures on the CPU; `differing` must be 0 ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md#an-exact-cull-done)). With `GpuVoxelCull=no` no layer is culled |
| `drawkeycheck <0\|1>` | `1` starts the draw key check, and `OPENYR_DRAWKEY_CHECK=1` in the environment starts it for a whole game: the keeping of object draws is turned off, and each object's draw in a recorded map pass is compared with its draw in the pass before, blit for blit. A `DRAW_KEY DIFFERENCE <class> <type> <part>: ...` line, at most 40 of them, names each kind of object whose blits changed while its draw key and place did not, with the first value that differs then and now. `0` stops it and logs the `DRAW_KEY` counts for each class and part; with the environment variable alone the counts come every 1,000 passes ([GPU_MAP.md](GPU_MAP.md#draw-keys)). It needs a recorded pass: `GpuRender=yes`, or `gpureplay` or `gpucheck` on |
| `drawpurecheck <interval>` | Starts the draw purity check: the game state a save would hold (without the values that follow the computer's clock and without the player's view, but with the random generator) and each object's sync checksum are compared before and after every draw of the map view (every second draw with `2`, and so on). A `DRAW_PURE frame <n>:` line names each object and saved value a draw changed, once for each class of object and value, with the source line that saves the value when the source tree is on the computer. `0` stops the check and logs `DRAW_PURE checked yes, draws that changed the game state <n>, changed values <n>`; `checked no` means no draw was checked. `-DRAWPURECHECK=<interval>` on the command line, or `OPENYR_DRAW_PURE_CHECK=<interval>` in the environment, runs the check for a whole game without the closing line. Each checked draw saves the state twice, so a large map plays many times slower ([PERF_REWORKS.md](PERF_REWORKS.md#rework-c-simulate-and-draw-in-parallel)) |
| `renderitemcheck <0\|1>` | `1` starts the render item check: each step of a draw pass for an object of a converted kind (terrain objects) is made from the object and from its render item with nothing drawn, and the `Draw_Shape` calls of the two are compared. A `RENDER_ITEM DIFFERENCE` line names the pass, the object and the first argument that differs, once for each kind of object, and ends with `the item is stale` when an item filled at that moment gives the object's calls, or `a fresh item differs too` when the item or its draw lacks a value. `0` stops the check and logs `RENDER_ITEM checked yes, draws that differed <n>, of them from a stale item <n>`; `checked no` means no compared step drew anything. The check fills the scene even with `RenderItems=no`. `OPENYR_RENDER_ITEM_CHECK=1` in the environment runs the check for a whole game without the closing line ([PERF_REWORKS.md](PERF_REWORKS.md#stage-2-render-items)) |
| `renderscene` | Logs `RENDER_SCENE fills <n>, fill time <ms> ms in all, terrain items <n>`: the game frames the render scene was filled for, the time the fills took together, and the terrain items of the last fill |
| `gpubatchcheck` | With `GpuRender=yes`, holds the script while the GPU draws the scene as it stands twice, the second time with every voxel blit in draws of its own, and logs one `GPU_BATCH` line: the game frame, the blits, the voxel layers, the pixels compared and `differing`, the pixels in which the two pictures differ, which must be 0 ([GPU_DIRECT_VOXELS.md](GPU_DIRECT_VOXELS.md#shared-draws-for-voxel-blits-done)). It logs `AUTOTEST gpubatchcheck FAILED` when the GPU draws no two passes within 10 seconds, as with `GpuRender=no`. With `GpuVoxelBatching=no` both pictures are drawn the same way |
| `keptdrawcheck` | With `GpuRender=yes`, holds the script while the GPU records the scene as it stands four times: with every object drawn, with the object draws kept from that pass (`GpuKeptDraws`), and twice more with every object drawn. Logs one `GPU_KEPT frame F blits N writes W kept draws K differing D click entries C differing E pass values differing V control V2 pixels differing P control P2` line, with `, first <type>` after it when a kept draw differs. `K` is the draws the second pass took from the first, and `D` how many of them differ from the same object's draw in the third pass. `E` is the click list entries that differ between the second and third pass. `V` is the blits and writes in which the second and third pass differ as wholes, and `V2` the same count for the third and fourth pass, a control for draws that read a clock. `P` is the pixels in which the passes differ when replayed in software, which needs `GpuVoxels=no`. See [GPU_MAP.md](GPU_MAP.md#draw-keys). |
| `presentdigest <0\|1>` | `1` logs one `PRESENT_DIGEST` line at each present that reaches the presenter, with the game frame, the present index and a hash of the frame and the map layer. `0` stops the lines. See [Comparing presented frames](#comparing-presented-frames) |
| `musicstage` | Writes sample files into the `Music` folder of the user directory unless they are there: two valid WAV tracks, an empty MP3, a text file named `.ogg` and a text file |
| `musicscan` | Reads the `Music` folder again and logs each track found or skipped, as the game does at start-up |
| `musicmode <Both\|Stock\|Custom>` | Sets `CustomMusic` and logs how many tracks the music list then offers, and how many of those are custom |
| `musiclist` | Logs each custom track with its title, whether the list allows it and its length in seconds |
| `musicopen <n>` | Opens the n-th custom track's stream at no volume, counting from 0, logs `opened` or `failed`, and closes it |
| `perflog <0\|1>` | Turns the once-a-second Perf lines on or off, as `PerfLog=` under `[Options]` does. The format is in [PERFORMANCE.md](PERFORMANCE.md) |
| `perfoverlay <0\|1\|2\|report>` | Sets the performance overlay to off, Basic or Detailed, as its key does, and logs `AUTOTEST perfoverlay <level> recording <0\|1>`. The overlay then logs `AUTOTEST perfoverlay drew level <Basic\|Detailed>` the first time it draws at that level, and `AUTOTEST perfoverlay area <x>,<y> <w>x<h> scale <percent> opacity <percent>` whenever the box it may cover changes. `report` logs the numbers the overlay shows; they depend on the machine. See [PERFORMANCE.md](PERFORMANCE.md#performance-overlay) |
| `perfwindow <start\|report> [name]` | `start` marks the start of a window. `report` logs `AUTOTEST perfwindow <name> <ms> ms frames N avg A worst W stall S presents P gap avg G worst H`: the game frame intervals and the gaps between presents recorded since the mark, in milliseconds, with the stall, the time the frames take beyond the window's median frame, as the `Pacing` and `Perf gap` lines measure them. The first `start` turns the recording on for the rest of the run, without the lines `perflog 1` writes. The numbers depend on the machine |
| `slowdraws <ms>` | Logs a `SLOW_DRAW <frame\|draw\|present> frame <n> <ms> ms events: ...; phases: ...` line for every game frame whose logic, every draw and every present that takes at least that long: the events noted since the draw before (`fallback (<reason>)`, `layer redraw`, `large upload`, `atlas full`, `texture made`, `redraw asked (<caller addresses>)`, `voxels full`) and its phases of 0.5 ms or more. `0` stops the lines. Recording must be on (`perflog 1`). [GPU_DRAW_ALL.md](GPU_DRAW_ALL.md#the-slow-sample-log) describes the events |
| `drawstats <start\|report> [name]` | `start` begins a window. `report` logs, for the game frames, draws and presents since the start, `AUTOTEST drawstats <name> <kind> ms count N avg A p50 B p99 C p99.9 D worst W` (logic time for a game frame), the same for the game frame intervals and the gaps between presents (`<kind> interval`), and `AUTOTEST drawstats <name> events fallback N, layer redraw N, ...`. The percentiles are nearest-rank. Recording must be on (`perflog 1`). The times depend on the machine |
| `drawevents` | Logs `AUTOTEST drawevents fallback <n>, layer redraw <n>`: the map passes drawn in software and the redraws of the whole tile layer since the step was last run. The first run starts the count and logs 0 for both |
| `chatshow <word>` | Shows the word in the message list as a chat message from the player to everyone, as a received message is shown, and logs the `CHAT shown` line |
| `firelog <0\|1>` | `1` writes `AUTOTEST fire frame <n> <type> weapon <weapon> burst <i> from x,y,z at <target>` each time an object fires a projectile: the game frame, the shot's place in its burst counting from 0, the point the projectile starts from, and the target's type, or `cell`. `0` stops the lines |
| `logicailog <0\|1>` | `1` writes `AUTOTEST logicai frame <n> <slot> <type>` for each object `LogicClass::AI` runs the AI of, in list order, with its place in the logic list and its type (`-` for a non-techno). An object that leaves the list during its AI makes the next one miss its AI that frame, as in gamemd (`0055afb0`). `0` stops the lines |
| `missiontext <text>` | Shows the whole rest of the line (spaces kept) in the message list for ten seconds, as a mission's text action does, and logs `AUTOTEST message "<text>"` |
| `showfps <0\|1>` | Sets the `ShowFPS` option |
| `fpslayout` | Logs `AUTOTEST fpslayout counts <row> messages <row> overlap <0\|1>`: the row where the `ShowFPS` counts start, the row below the message list (0 when it is empty), and whether the counts start above that row. `tests/autotest/fps-counter-messages.txt` expects overlap 0 |
| `gamespeed <0-6>` | Sets the game speed option, as the game controls slider does. The pacer and the animation delay tables read it |
| `speedorder <0-6>` | Sends that game speed to every player, as the in-game options do in a network game, where the other players see a message naming it |
| `classicspeeds <0\|1>` | Sets the `ClassicGameSpeeds` option, which picks gamemd's solo frame lengths in place of the multiplayer table. `pace` logs the table it used |
| `pace` | Logs `AUTOTEST pace speed <n> <skirmish\|campaign\|network> target <ms> ms <fps> fps`: the frame length the pacer aims at now. It reads the target, not the clock, so the log is the same on every machine |
| `paceprobe <start\|report> [name]` | `start` begins counting game frame intervals. `report` logs `AUTOTEST paceprobe <name> short frames <n>`, the frames that ended more than 3 ms before the target length (0 when the pacer never makes up for a slow frame), and `AUTOTEST paceprobe-times` with the mean and longest interval, which depend on the machine |
| `slowframe <ms>` | Sleeps that long inside the game frame, as a spike in the game logic would |
| `framelength <ms>` | Adds that much to every game frame of this copy in a network match, as a machine with a slightly slower clock would, so the other copies wait for its data part of each frame. 0 ends it |
| `findpath <TypeID> <x> <y>` | Runs a path search for each of the player's foot objects of that type, from its cell to the cell, and writes `findpath <type> from x,y to x,y: found` or `none`. The cell may lie outside the cell grid, where the search finds no path |
| `pathahead <TypeID> <x> <y>` | Each foot object of that type, whoever owns it, keeps the first step of its path and searches on from there to the cell, as a driving object does before its path runs out. Writes `pathahead <type> at x,y to x,y: found`, `none` or `no first step` |
| `enemyfindpath <TypeID> <x> <y>` | `findpath` for the foot objects of that type that the player does not own. A computer house's infantry cannot enter a crate cell |
| `cellwalk <TypeID> <x> <y>` | For each of the player's foot objects of that type, runs `Test_Cell_Walk` from its cell to the cell and writes `cellwalk <type> from x,y to x,y: <distance or none>, slot <s> record <r> of <n>`: the cell's slot in the zone tables, the record the game reads for it (a cell off the playfield square gets the first or the last) and the number of records |
| `cellthreat <x> <y> [house]` | Writes `cellthreat <x>,<y>: <n>`: the threat value the named house, or the player's house, has for the cell. A cell off the map has no region and gives 0 |
| `removecrate <x> <y>` | Takes the crate off the cell as a pick-up does, without a unit entering it, and writes the cell's overlay |
| `entergrid <TypeID> <x0> <y0> <x1> <y1> [at <x> <y>] [height]` | Writes one `entergrid <y>` line per row of the box for the first foot object of that type, whoever owns it, or with `at` the one on that cell. `+` marks a cell the object can reach by stepping from cell to cell with the entry and height rules of the regular path search, over the whole map and with no path length limit; bridge decks and tunnels are not followed. `.` marks a cell it could enter but cannot reach, and a digit is the `MoveType` that `Can_Enter_Cell` gives for an unreached cell checked on its own (7 is no entry). With `height` each row is followed by a line of the cells' heights. A `+` on a goal that the path search fails to reach points at the search; no `+` points at the map |
| `move <TypeID> <x> <y>` | Orders the player-controlled units, infantry and aircraft of that type (see `select`) to the cell; structures are not moved |
| `moveonto <TypeID> <x> <y>` | Orders the player's units, infantry and aircraft of that type to move onto the first object on the cell, with the object itself as the destination, as a forced move onto a soldier does |
| `stop <TypeID>` | Sends the Stop command's idle event to the player's objects of that type that can move or fire. It logs how many it sent |
| `idle <TypeID>` | Calls `Enter_Idle_Mode` on every object of that type, of any house, and writes its mission before and after and its ammunition |
| `givemission <TypeID> <Mission>` | Queues the named mission (`Assign_Mission`, mission names as `Mission_Name` writes them) on every object of that type, of any house, and writes its mission before and after and the mission it has queued |
| `attack <TypeID>` | Orders the player-controlled objects of that type (see `select`) to attack the nearest structure of another house that has a construction yard |
| `view <x> <y>` | Centres the view on the cell |
| `panview <dx> <dy>` | Moves the view by that many map pixels, as scrolling does, and writes the view position before and after |
| `follow <TypeID>` | Keeps the view centred on one of the player's objects of that type, until the next `view` |
| `record <frames>` | Saves a screenshot every that many frames; `record 0` stops |
| `film <pictures> <name>` | Sends every game frame from then on to the named pipe `\\.\pipe\<name>` as raw BGRA, that many pictures a frame, evenly spaced on the way from the frame before. A program such as ffmpeg reads them there, so no picture is saved. The game waits up to two minutes for the reader and then for every picture; `film off` ends it |
| `dump` | Writes the player's credits, structures and units, with their missions and movement, to the debug log |
| `enemies` | Writes the other houses' structures and their unit and infantry counts to the debug log |
| `iq` | Writes each house's base IQ (the map's `IQ=`, 0 for a skirmish computer), its effective IQ, and whether each [IQ] gate is open for it |
| `owners <TypeID>` | Writes the type's owner bits and each house's country bit to the debug log |
| `canbuild <TypeID>` | Writes each house's own and acted country, the type's `RequiredHouses` and `ForbiddenHouses`, and whether `Can_Build` allows the type for that house now |
| `bridgeoptions` | Writes `bridgeoption <class> <type>` for each type the agent bridge lists in its observation's `options` ([PLAYTEST.md](PLAYTEST.md)) |
| `anims` | Writes the first entries of the animation list to the debug log |
| `liveanims [TypeID]` | Writes each live animation, or only those of the named type, with its cell, loops left, delay, rate, stage, and whether it is attached to a cell or an object, then how many it listed. With `sounds 1`, each update of an animation with a start sound writes a `Sound follows:` line at its cell |
| `particlepalette <TypeID>` | Writes the `Palette` key of the particle type and whether that palette file was found. A type without one logs an empty name and draws with the animation palette |
| `particles [TypeID]` | Writes each live particle, or only those of the named type, with its animation state, the frames between state steps, translucency, speed, drift, position and flight path, then how many it listed |
| `animcolors [TypeID]` | Writes the color scheme, the palette file (`-` for none) and the light each live animation, or only those of the named type, is drawn with in place of the animation palette, as `animcolors <type> scheme <n> palette <file> light <n>`. Scheme -1 means its own palette. An `AltPalette` animation also gets `remap <n>`, the color scheme it takes its house colours from |
| `typeart` | Notes the size and frame count of the picture each object type has in memory, cameos included, and lists the types that have lost theirs or have another one since the last `typeart` (`typeart lost <kind> <type>, was <w>x<h> frames <n>`, `typeart changed ...`), then how many. A `typeart` before a save and one after the load show whether the load finds the same files as a new game |
| `killanims <TypeID>` | Deletes every live animation of the type, as an animation removed by another system would be, and logs how many it deleted |
| `vanims [TypeID]` | Writes each live voxel animation, or only those of the named type, with its position and cell, then how many it listed. With `sounds 1`, each update of an animation with a start sound writes a `Sound follows:` line at its cell |
| `movesounds [TypeID]` | Writes each foot object, or only those of the named type, with its cell, whether its move sound is playing, the frames left before it ends, and the sound, then how many are playing. With `sounds 1`, each update of a playing move sound writes a `Sound follows:` line at its cell |
| `psoffset <TypeID>` | Writes the type's `DamageSmokeOffset` and `DamSmkOffScrnRel`, then the offset its damage smoke and spark systems are placed at, in leptons |
| `veinholes` | Writes each veinhole monster with its cell, state, drawn frame, growth timer in frames, veins grown and cells queued, then how many there are |
| `truecolour <NAME.SHP>` | Writes whether a PNG replaces that shape (see [TRUECOLOUR.md](TRUECOLOUR.md)), whether the shape is an SHP (`shp`) or was made from a sheet that has none (`png-only`), with the shape's frame count and size, the sheet's size, the frames it covers, whether it has a house-colour mask, whether the shadows come from the PNG or the SHP, and the centre pixel of its first frame |
| `truecolourdir <path>` | Adds a directory to the places the game looks for files, so a test can supply PNG sprites without copying them into the game directory; a PNG not found before is looked for again |
| `exportshape <NAME.SHP> <out.png>` | Writes every frame of that shape to a PNG sheet in the layout [TRUECOLOUR.md](TRUECOLOUR.md) reads, coloured with the current theater's unit palette, with index 0 transparent; when the shape has house-colour pixels, also writes `<out>_hc.png`, the matching house-colour mask. The output path is the rest of the line |
| `requirera2` | Ends the run at load with an `AUTOTEST error` line and exit code 1 when the mission has no Red Alert 2 house numbering: no Red Alert 2 campaign entry names it (as under a total conversion, or with `[Missions] RedAlert2=no`), or the RA2Rules file is missing. It takes effect when the script is read, before the first game frame, whatever frame the line names |
| `requirefile <name>` | Ends the run before the mission loads, with an `AUTOTEST skipped` line and exit code 0, when the game finds no file of that name. A script for a mod or mission pack that is not always installed names one of its files, such as the map it plays. It takes effect when the script is read, whatever frame the line names |
| `include <script>` | Plays the steps of another script in this line's place, in that script's order and at its frames, as if they were written here. A relative path is taken from the folder of the script given to the runner. That script's own `; Run:` line is ignored, so a variant of a script is a file with its own Run line and one `include`, such as the `classic-fw-*` scripts, which play each `classic-*` script with `HudFramework=yes`. Includes nest at most four deep; a file that cannot be read logs `AUTOTEST include <script>: cannot be read`. It takes effect when the script is read, whatever frame the line names |
| `recordreplay <name>` | Records the skirmish or multiplayer match that starts to `Replays/<name>` in the user directory, as `RecordReplays=yes` does. It takes effect when the script is read, whatever frame the line names. See [REPLAYS.md](REPLAYS.md) |
| `playreplay <name>` | Starts the match from the replay `<name>` in the `Replays` folder and plays its recorded events in place of the orders this script and the player give, as `-REPLAY=` does. [REPLAYS.md](REPLAYS.md) has the result line and exit codes. It takes effect when the script is read, whatever frame the line names |
| `latespectators <seconds>` | Serves the next network match to late spectators with that delay, whatever the lobby says, on the TCP port with the number of the game's UDP port. It takes effect when the script is read. |
| `watchlive <address> <port>` | Watches the match that runs on that machine, in place of the launch file's match ([REPLAYS.md](REPLAYS.md#late-spectators)). The result line and the exit codes are those of a replay. It takes effect when the script is read. |
| `boxanswer yes\|no` | An unattended run shows no message box: the log gets `AUTOTEST box:` and the text of the box, and a yes-or-no box is answered with this, `no` without the line. It takes effect when the script is read, whatever frame the line names |
| `loadshot <name>` | Saves what the window shows each time a loading screen is complete, as `<name>-<count>.tga` in the `Screenshots` folder. It takes effect when the script is read, before the first game frame, whatever frame the line names. It needs no `-Campaign` or `-Map`: whatever game starts shows its loading screen, a skirmish its match screen by default, a campaign mission (`-Campaign -Map`, or a `-Menus` run whose `ui` steps press Play) its mission picture. A game with no loading screen, such as a debug map, logs `AUTOTEST loadshot: no loading screen was shown` once, at its first frame, and saves nothing. Each loading screen also logs `AUTOTEST loadsides <kind> left=R,G,B right=R,G,B`: what fills the screen beside the layout (`none` when the screen has no bars, `black`, `blurred` or `widepicture`) and the average colour of the left and right bar in eighths of full brightness, `none` for a bar the screen lacks |
| `loadsteps [name]` | Logs `AUTOTEST loadstep <percent>% <text>` at each step of the loading notice ([INGAME_UI.md](INGAME_UI.md#loading-notice)), which shows only with the modern menus. With a name it also saves what the window shows at each step, as `<name>-<count>.tga` in the `Screenshots` folder, and logs `AUTOTEST stepshot <path>`. It takes effect when the script is read, before the first game frame, whatever frame the line names |
| `framedump <fps\|all\|0> [name]` | Saves what the window shows each time a frame is presented, in menus, on loading screens and in the game alike, as `<name>-<index>.tga` in the `Screenshots` folder (the name defaults to `frames`), and writes `<name>-times.txt`, one `<index> <ms>` line per file with the ms since the dump began that the frame was presented, so a video can be made at true speed. A number is the most frames saved per second of wall time, `all` saves every present, `0` or `off` stops and logs `AUTOTEST framedump <name> stopped after <n> frames, <m> skipped`. A frame that is due while the last one is still being written is skipped, so the times file shows the gap. A line on frame 1 or earlier takes effect when the script is read, before any game frame, so it also covers the first loading screens; a menu script uses `ui framedump <fps\|all\|0> [name]`, which runs on the menu clock. It writes through the same capture as `windowshot` and has no player setting. At 4K each file is 32 MB, so film at the game's 1920x1080 frame size or less |
| `loadpace <ms>` | Holds each step of the loading notice for that many ms, presenting frames, so the progress bar of a loading screen fills slowly enough to film. `0` leaves loading at full speed. It takes effect when the script is read, whatever frame the line names |
| `triggers [all]` | Writes the trigger types with their owner, how many events and actions each holds, the events they wait for and whether a live trigger of each is enabled (only the enabled ones, unless `all`), then every tag with the objects and cells it rides on, and the local and global variables that are set |
| `restart` | Asks for the Restart mission command that the options menu gives in a campaign |
| `trackers` | Writes how many trigger types, tag types, events and actions there are, and `exact` when the removal trackers list exactly them, with no event or action among the other types; `WRONG` otherwise |
| `detachlists [on]` | `detachlists on` turns on the detach check with the referrer list check from this frame. `detachlists` audits the lists and writes the totals so far: broadcasts, walk visits, list visits, changed holders, and the missed, stale and unlisted counts, which are 0 while every pointer store went through `Set_Ref`. The line `detach lists drove N broadcasts with V visits, L to listed holders; the walk finished F; C walk index checks` counts the broadcasts that visited the lists in place of every holder, and the visits of a checked walk that added or removed a holder; with the check on from the start N stays 0, because the check walks. `OPENYR_REFERRER_TIME=1` adds the `detach lists keeping` and `detach lists short holder list` lines ([PERFORMANCE.md](PERFORMANCE.md#referrer-lists)). |
| `typecounts` | Writes how many structure, vehicle, soldier and aircraft types there are, and any whose ID is not a plain name, which is how a list read as one name shows up |
| `airstrike <TypeID>` | Writes each object of that type, whoever owns it, with the frame its next airstrike is ready, the weapon its target gets and whether that is an Airstrike weapon, and each plane its strike still has out, with its cell, mission, ammunition and target. A structure an airstrike attacks also gets an `airstrike tint stage S light L` line: the stage of its brightness pulse and the brightness a cell at 1000 draws it at |
| `wherewalk <TypeID>` | Writes each soldier, vehicle or aircraft of that type, whoever owns it, with its current and queued mission, whether its locomotor is moving or really stepping, the destination and next cell the locomotor holds, its speed and its path and blockage delays. For finding why a unit stands still on a move |
| `animlog <TypeID>` | Writes each object of that type, whoever owns it, with its walk counter and the body voxel frame that counter selects, its turret frame and facings, whether its locomotor moves, its target, and whether a DiskLaser ring is active |
| `plantbomb <TypeID>[:<Weapon>]` | Fixes an Ivan bomb to each of the player's objects of that type, planted by the player's first soldier, as the bomb icon draws over it. With a weapon, its `IvanBomb.` keys apply to the bomb. Writes the cell and the frame the bomb goes off |
| `plantbombany <TypeID>[:<Weapon>]` | Like `plantbomb`, for the objects of that type on the map whoever owns them |
| `enemybomb <TypeID>[:<Weapon>]` | Like `plantbombany`, planted by the first soldier that is not the player's |
| `bombseen <TypeID>` | For each object of that type with an Ivan bomb, whether the player sees the bomb |
| `planguard <TypeID> x y` | Gives each of the player's foot objects of that type a guard area order on the cell. While planning is on, the order is recorded as a planned leg |
| `forceattack <TypeID> x y [control] [radius]` | Orders the player's objects of that type to force-attack the object on that cell, or the ground there, as a Ctrl+click does. Autotests never report Ctrl as held, so the order is given directly. With `control`, the objects of a house the map marks `PlayerControl=yes` are ordered too. With a `radius` in cells, only the objects within that distance of the target are |
| `lineoffire <TypeID> x y` | Logs whether the player's objects of that type have the target on that cell in range and a clear line of fire with the weapon they would use |
| `embark <TransportTypeID> <PassengerTypeID> [here]` | Puts a new passenger of that type straight into each of the player's transports of the first type, whatever its size or the terrain. With `here`, one of the player's objects of that type on the map goes aboard as it is, even in flight |
| `grinder <TypeID>` | Sends the player's objects of that type into the player's nearest grinder, as a script step does, and logs for each whether it found one and its queued mission |
| `planmove <TypeID> x y` | Gives each of the player's foot objects of that type a move to the cell, as a click on the ground does. While planning is on, the move is recorded as a planned leg |
| `crowd place x y <count> [types]`, `crowd order x y`, `crowd <report\|left> [radius]` | Puts a group of the player's units on the free cells nearest to x,y, one to a cell, of the types in turn (`E1,MTNK,E2,HTNK,DOG,FV`); orders each of them to a cell as a click does; counts those that stand within the radius of the goal (6 cells), move, or stand elsewhere. `left` also lists each unit that has not arrived. The `crowdtime` line has the path search time per frame since the order or the last report, which differs from PC to PC |
| `cmove <TypeID> x y` | Orders the foot objects of that type on the map that the player does not own to move to the cell |
| `quantity <TypeID>` | Writes how many of that type each house is counted as having, owned and active, which are the two counts the map events read. A structure uses the building counts, a unit, infantry or aircraft type its own |
| `where <TypeID>` | Writes each object of that type, whoever owns it, with its cell, mission, destination, target and strength, with the attack-move order as above, then a `usable` line with whether its cell lies in the usable area (`inlocal`); a soldier also gets a line with its action and whether it is dug in; a teleporting object gets its warp phase (0 idle, 1 waiting on its cell, 2 holding after landing, 3 clearing the landing cell, 4 clearing it again after a change of cell, 5 setting down, 6 checking the landing), the frame the phase ends, whether it is warping, whether a chrono warp holds it, whether it is selected, and whether a temporal beam is erasing it (`warped`) |
| `landed <TypeID>` | Writes the live objects of the type that are on the map and not in limbo, then how many of them lie outside the usable area (`inlocal 0` in `where`), with the cell of each one that does |
| `quantity <StructureID>` | Writes how many of that structure each house is counted as having, owned and active, which are the two counts the map events read |
| `killhouse <House> [kind] [TypeID...]` | Destroys the buildings (kind 1), the vehicles, soldiers and aircraft (kind 2) or everything (kind 0, the default) the house owns, with one of the player's objects as the attacker. Kind 3 destroys only the vehicles, soldiers and aircraft on cells the player can see. A soldier that a temporal weapon is erasing is left to that weapon. Types named after the kind are spared. An underscore in the name stands for a space |
| `mpainodes yes` or `mpainodes no` | Sets the scenario's `UseMPAIBaseNodes` flag, as a map's `[Basic]` section would |
| `killtag <Tag>` | Destroys every object that carries a tag of that ID or name, with one of the player's objects as the attacker |
| `allies <House>` | Writes one line for each house the named house counts as an ally. An underscore in the name stands for a space, and `#<n>` names the house at position `n` in the house list |
| `missiontimer` | Writes whether the mission timer is running or stopped, the frames it has left and its label key, which is empty for the default label |
| `counts <House>` | Writes the house's owned unit, building, infantry and aircraft counts (`CurUnits` and so on), then its active unit and soldier counts, which the Destroyed all units and Destroyed all events read and which leave out soldiers held inside a building; an underscore in the name stands for a space |
| `kills <House>` | Writes the vehicles, soldiers and aircraft, then the structures, the house has destroyed of others, and the same two counts of what it lost |
| `mapobjects` | Writes every object on the map in short form, several to a line behind the name of their house: `<type>/<rtti>/<x>,<y>/<strength>`, with an `i` after an insignificant one. `mapobjects done: <n> objects` ends it |
| `listhouse <House>` | Writes each object the house has in the technos list, limbo'd ones included, with its cell (`-` in limbo), limbo and active state, strength, transporter, cargo, team, a building's occupant count and whether the player can see its cell (`visible`), followed by a `disguised as` line for a disguised object; then the active land, naval and infantry counts and the owned counts. An underscore in the name stands for a space |
| `soldierwatch <TypeID\|->` | From the next frame on, writes a `SOLDIER` line on every game frame for each soldier of that type, whoever owns it: the frame, its object number, house, whether it is in limbo (inside a structure), cell and coordinate, mission, queued mission, whether it has a destination, whether it is moving, and strength. `-` stops the lines |
| `loadwatch <last frame> <TypeID>` | Until that frame, writes a `LOADWATCH` line each game frame for every transport of that type (cell, mission, radio contact, passengers, destination, owner house, whether it moves or turns, whether it is tethered, height), for every soldier on an Enter mission, for the team's member list every 10 frames, and one whenever a scenario local variable changes |
| `allhunt <House>` | Runs the house's all to hunt order, as the All to Hunt trigger action does. An underscore in the name stands for a space |
| `transfer <TypeID>` | Gives the first live object of that type that a computer house owns to the player through `TechnoClass::Set_Owning_House`, the path a mind control capture takes |
| `aistrike <TypeID> x y` | the computer players' objects of that type attack what stands on that cell, as strike does for the player's |
| `cameopcx <TypeID>` | writes the PCX cameo name the sidebar draws for the type, and whether its alternate cameo is showing |
| `wrench <TypeID> <House>` | writes each structure of that type, whoever owns it, with its owner, whether it is repairing, and whether the named house sees its repair wrench when the cell is not shrouded (`EnemyWrench`) |
| `radial <TypeID>` | writes each structure of that type with its owner and whether the player sees its radial indicator (`BuildingClass::Is_Radial_Indicator_Shown`) and the ring's radius in cells |
| `radialtype <TypeID>` | writes the radius in cells of the ring shown while a structure of that type is placed |
| `canmove <TypeID>` | writes whether each of the player's objects of that type on the map takes a move order from the player (`TechnoClass::Can_Player_Move`); for a structure, whether it can undeploy |
| `attackvoice <TypeID> x y` | writes the weapon-specific reply each of the player's objects of that type gives to an order to attack what stands on the cell (`VoiceIFVRepair`, the weapon attack voices), or `none` when its `VoiceAttack` answers |
| `exp <TypeID>` | writes the experience of the player's objects of that type |
| `fall <TypeID> <height>` | puts the player's objects of that type that high in the air, falling, with or without a parachute as the type's animations decide |
| `flash <TypeID>` | writes the flash count of each object of that type, whoever owns it |
| `forceshield <TypeID> <frames>` | puts the objects of that type that the player or an ally owns under the Force Shield for that many frames, as the superweapon does, and writes the frames each has left. Infantry get the shield set directly, because the real shield destroys a soldier (`InfantryClass::IronCurtain`, 0x522600) |
| `paralyze <TypeID> <frames>` | holds the player's foot objects of that type still for that many frames, as a Giant Squid's grip does (`ParalysisTimer`), and writes the timer |
| `graphic <TypeID>` | writes the art name the type draws and reads its art keys from |
| `lighting` | writes the ambient light now and wanted, whether a storm or dominator blast lights the map, and the tint the tile palette wears |
| `link <kind>:<TypeA>:<TypeB>` | ties the player's objects for a test: spawn (TypeA is TypeB's spawner), mindcontrol (TypeA controls TypeB), passenger (TypeB fires from inside TypeA, an open-topped transport) or airstrike (TypeB is a plane of TypeA's air strike) |
| `lose <TypeID>` | gives the first object of that type the player owns to the first computer house with a construction yard through Set_Owning_House |
| `maphelp` | writes the help text of the object under the pointer (windowmove puts the pointer there) |
| `scenarios` | writes the scenarios on the multiplayer map list |
| `seatflh <TypeID>` | writes the passenger seat mountings (AlternateFLH) of the type |
| `primary <TypeID>` | Toggles the primary flag of the player's first structure of that type, as the structure's self action does when the house has more than one factory of its kind |
| `factories` | Writes each structure that builds something, whoever owns it, with what it builds (`vehicle`, `infantry`, `aircraft` or `structure`), whether it is naval, whether it is its house's primary factory and whether it is in limbo |
| `kill <TypeID> [1]` | Destroys every computer object of the type with no attacker, the C4 warhead forced; with a `1`, every player object of the type instead |
| `deleteinside <TypeID>` | Deletes every soldier, vehicle or aircraft of the type that is in limbo (a passenger or a tunnel occupant), whoever owns it, without killing it first, and logs each |
| `sinkrow <TypeID>` | Logs, for each object of the type, whether it is sinking, the waterline row it keeps for drawing and its sync check value |
| `hollow <TypeID>` | Sets the strength of the player's factory-held object of that type to zero while it is in production, so it leaves the factory with no radio link (the state of an internal dummy unit). It logs each object it sets. |
| `setlocal <index> <value>`, `setglobal <index> <value>` | Gives a scenario variable the whole number, as a trigger action does. The stock events and actions take any number but 0 as set |
| `anger` | Logs for each house its enemy, the frames between two of its teams and its anger at every other house, such as `anger of 1: enemy 0, team every 800, 0=50` |
| `variables` | Logs every scenario variable that is not 0, such as `variables: local 5=12 global 0=1` |
| `stockcheck` | Reads every VXL, HVA, SHP and PCX that the art and rules INI files name, through the game's own loaders, and logs each one a loader refuses with its reason; the summary counts what was read and lists the MIX archives attached with their entry counts |
| `previewtime` | Reads the preview of each map on the multiplayer list that is on hand, three times, and logs how long each pass took |
| `dumpfile <name>` | Copies the file the game finds under that name, from a MIX or the game folder, to `dump-<name>` in the working directory, and logs its size |
| `mixof <name>` | Logs each attached MIX archive that holds that name, in lookup order, with its size; the first one is the copy `Retrieve` returns |
| `tagevent <TypeID, general or cell>[@<House>] <event> [<persistence> [x y]]` | Makes a trigger with the actions of a `tagactions` step before it, or with none, owned by the player's house or the named one, that waits on one event written as a map's `[Events]` line writes it after the count, such as `81,2,1,GAPOWR`. Its tag rides on every object of the type, only the one on cell x,y when a cell is given, with `general` on no object, polled every frame as a map's general tags are, or with `cell` on the cell x,y itself, as a map's `[CellTags]` entry puts it. The persistence is `0` (volatile, the default), `1` or `2`, as a map's `[Tags]` gives it. The log gets `<n> attached`, then an `AUTOTEST   sprung ATEV<n>` line each time the trigger springs. A later `trigaction` runs with this trigger |
| `trigaction <number>[@<House>] <value> <waypoint>` | Carries out the trigger action with that number for the player's house, or for the named house with an underscore in place of a space, as a trigger would. The value fills the action's number, house or time field and the waypoint its waypoint field. An optional fifth number fills the field some actions read where others put a waypoint, such as the amount of Auxiliary Power (146). After a `tagtype` step the action gets that step's test trigger and first tagged object. The log gets `done` or `failed` |
| `tagactions <fields>` | Gives the trigger of the next `tagevent` step these actions, written as `trigactionline` takes them |
| `trigactionline <fields>` | Reads actions as a map writes them, such as `1,146,11,5,0,0,0,0,5000` (a count, then for each action its number and fields, with no spaces), and carries them out for the player's house with the trigger and object of the last `tagtype` step. For each action the log gets the action number, the value and extra number it read, and `done` or `failed`, and with more than one action also the tint of the scenario and of the first tile palette. Changes this copy only |
| `tagtype <TypeID>` | Attaches one test tag with one test trigger to every object of that type, whoever owns it, so that an action that works on the objects attached to its trigger (Kill Drivers Of, Set Group) has some. It logs how many objects it tagged. Changes this copy only |
| `hash [frames]` | Writes a hash of the game state to the debug log, and again every that many frames when given; `hash 0` logs once and stops the repeats |
| `hashcheck [frames]` | Logs `AUTOTEST hashcheck frame N same` when the state hash equals the one this process took at the same frame number earlier, `DIFFERS` when it does not, and `first` the first time. The hashes are kept through loads and new games, so a game loaded from a save logs `same` for each frame it plays again. The line holds no hash, so runs from different seeds log the same lines. Repeats every that many frames when given; `hashcheck 0` checks once and stops the repeats. `hashcheck total` logs `AUTOTEST hashcheck total: <n> same, <n> different` for the frames compared so far, a line that does not depend on the frame the script loaded at |
| `statecrc [frames]` | Writes three checksums to the debug log, now and again every that many frames when given: `objects`, which is `Object_CRCs` over every object's and object type's `Compute_CRC` and the scenario's (without its wall-clock elapsed timer), so two runs of the same game share it; `heaps`, the checksum of every game object's `Compute_CRC` alone (no object types, no scenario), which two runs of the same game share; and `targets`, which covers each object's `TarCom`. None of them is used by multiplayer sync, and logging them does not change the game; `statecrc 0` logs once and stops the repeats |
| `objectcrcs` | Writes one `objectcrc frame <n> <heap>[<index>] <crc>` line per game object and object type, for finding which object two runs or two games differ in. |
| `typecrc` | Writes a checksum of the rules and of each type list as a save would hold them (`AUTOTEST typecrc <list> <crc>`), one of all of them (`All`), and `Sync`, the multiplayer checksum (`Compute_CRC`) of every type. Some type data changes in play, so values taken at different frames of one game can differ |
| `packstate [label]` | Writes the mission pack whose rules and art are in force and the one whose files are searched (`-` for the game itself), how many archives are searched, and the text of the string table label |
| `typesread` | Writes the `typecrc` checksums, as `AUTOTEST typesread <n> <list> <crc>`, once the rules of each scenario the run loads are read, before the map. From the second load on it also writes `AUTOTEST typesread <n> sync same as the first` or `sync differs from the first`, and `image same as the first` or `image differs:` with the lists whose save image changed. It takes effect when the script is read, so it covers the first load and a `restart` |
| `syncrec on`, `syncrec <path>` | `on` starts the desync recorder: it keeps the recent scenario random draws, facings, targets, missions and animations with the code that made each one, and the debug log gets an `AUTOTEST syncrec outside frame logic` line, once per place in the code, for each of them made outside a game frame's logic, such as while drawing or waiting for the next frame. With a path, the step writes the recorded entries to that file in the out-of-sync report's format. The path cannot hold a space. Recording does not change the game |
| `speed <TypeID> [interval]` | Writes the current and target speed of the player's objects of that type that fly or jump, with their cell, height, mission and destination. A flying object's speed is a fraction of its full speed; a jump-jet object's is in leptons per frame. Repeats every interval frames when given |
| `sample <TypeID> <interval>` | Adds the type (`*` for every type) to the sampled types and writes, on every frame that is a multiple of the interval, one `AUTOTEST sample` line per object of the sampled types on the map, whoever owns it: frame, object number, type, owner's country, position `x y z` in leptons, strength, mission number, and raw 16-bit body and turret facings. An interval of 0 stops the lines and clears the types. The gamemd comparison harness (`scripts\yrcompare` in the workspace) reads the same fields from Yuri's Revenge, so keep their order and units |
| `samplechanges <interval>` | On every frame that is a multiple of the interval (1 for every frame, 0 to stop), writes one `AUTOTEST change` line for each object on the map, of any type and owner, that is new or differs from its last line: frame, object number, type, owner's country, position `x y z` in leptons, strength, mission number, raw 16-bit body and turret facings, veterancy value, frames of EMP left, cloak state (0 uncloaked, 1 cloaking, 2 cloaked, 3 uncloaking) and frames of Iron Curtain left. An object that has left the map or died gets one `AUTOTEST gone` line. The Mental Omega comparison harness (`scripts\yrcompare` in the workspace) reads the same fields from gamemd, so keep their order and units |
| `sampleprod <interval>` | On every frame that is a multiple of the interval, writes one `AUTOTEST prodhouse` line per house (frame, country, cash, power output, power drain, and its numbers of barracks, war factories and construction yards, and the number of nodes in its base plan; with it an `AUTOTEST basenodes` line, each time that number changes, listing the plan by structure name, `-1` for a defense and `-3` for a wall) and one `AUTOTEST prodfactory` line per factory (frame, its object number, owner's country, the object on the line or `none`, its step out of 54, frames per step, money still owed, and whether the line is suspended). An interval of 0 stops the lines. The gamemd comparison harness reads the same fields from Yuri's Revenge, so keep their order and units |
| `samplevet <interval>` | On every frame that is a multiple of the interval, writes one `AUTOTEST vet` line per object of the sampled types (see `sample`): frame, object number and veterancy value (below 1 rookie, 1 and above veteran, 2 and above elite). An interval of 0 stops the lines. The gamemd comparison harness reads the same field from Yuri's Revenge, so keep its order and units |
| `sampletrace <interval>` | On every frame that is a multiple of the interval, writes one `AUTOTEST trace` line per foot object of the sampled types (`sample`): frame, object number, type, current mission, queued mission, NavCom cell, and for a hover drive the destination, the next stop (each as leptons x,y,z) and the throttle asked for, applied and boosted. An interval of 0 stops the lines. The gamemd comparison harness reads the same fields from Yuri's Revenge, so keep their order and units |
| `spawntrack <TypeID\|off>` | Adds the type to the spawners followed. On every frame, writes `AUTOTEST   spawntrack frame <n> <owner type> <spawn type> status <node status> limbo <0\|1> dist <d> height <h> step <s>` for each spawn of those owners that is returning (status 4), and for the frame it is taken in (status 6, limbo 1): `dist` is its horizontal distance in leptons from the owner's centre, `height` its height over the owner's coordinate, and `step` its move since the frame before in leptons (-1 on the first line). `off` stops. `tests/autotest/spawn-return-lands.txt` expects a spawn to come down to under 20 leptons above its owner in the owner's cell before it is taken in |
| `sampletarget <interval>` | On every frame that is a multiple of the interval, writes one `AUTOTEST target` line per object of the sampled types (`sample`): frame, object number, type, house, current mission, the target's object number and type (0 and `-` for none, -1 and `cell` for a cell), the frames left on the rearm timer, the opportunity target flag (gamemd's `ShouldLoseTargetNow`) and the position in leptons. An interval of 0 stops the lines. The gamemd comparison harness reads the same fields from Yuri's Revenge, so keep their order and units |
| `samplevisible <interval> [house]` | On every frame that is a multiple of the interval, writes one `AUTOTEST visible` line per object of the sampled types (`sample`): frame, object number, type, house, cloak state (0 uncloaked, 1 cloaking, 2 cloaked, 3 uncloaking), cloak stage, whether the local player's sensors cover its cell (or the named house's), the visual character the local player is shown (0 normal to 5 hidden), its target's object number (0 none, -1 a cell), health, current mission and position in leptons. An interval of 0 stops the lines. The gamemd comparison harness reads the same fields from Yuri's Revenge, so keep their order and units |
| `samplesuper <interval>` | On every frame that is a multiple of the interval, writes one `AUTOTEST super` line per present super weapon of every house: frame, the house's country, the weapon type's name, whether it is charged, whether it is suspended (on hold for want of power) and the frames left on its charge timer. An interval of 0 stops the lines. The gamemd comparison harness reads the same fields from Yuri's Revenge, so keep their order and units |
| `sampleai <interval>` | On every frame that is a multiple of the interval, writes one `AUTOTEST ai` line per computer house (not passive): frame, the house's country and the frames left on its AI timer. When the timer runs out the house runs its AI pass, which fires a charged super weapon, and the timer restarts at 106 to 112 frames. An interval of 0 stops the lines. The gamemd comparison harness reads the same field from Yuri's Revenge, so keep their order and units |
| `samplecrates <interval>` | On every frame that is a multiple of the interval, writes one `AUTOTEST crate` line per crate on the map: frame, the crate's slot (0 to 255), its cell `x y` and the frames left on its timer. A crate is placed with a timer of a random length between `CrateRegen` times 450 and 1800 frames; when it runs out the crate is removed and another is placed. An interval of 0 stops the lines. The gamemd comparison harness reads the same fields from Yuri's Revenge, so keep their order and units |
| `sampleslaves <interval>` | On every frame that is a multiple of the interval, writes one `AUTOTEST slaves` line per slave manager (every Enslaves unit or structure): frame, the owner's object number and type, whether it is a `unit` or a `building`, the miner state (0 idle, 1 seeking, 2 moving, 3 waiting, 4 deploying, 5 working, 6 packing) and each node as `status:slave number` (status 0 docked, 1 scanning, 2 moving, 3 harvesting, 4 returning, 5 reloading, 6 dead; slave number 0 for none). An interval of 0 stops the lines. The gamemd comparison harness reads the same fields from Yuri's Revenge, so keep their order and meaning |
| `samplebullets <interval>` | On every frame that is a multiple of the interval, writes one `AUTOTEST bullet` line per live projectile: frame, object number, type and position `x y z` in leptons. An interval of 0 stops the lines. The gamemd comparison harness reads the same fields from Yuri's Revenge, so keep their order and units |
| `sampleharvest <interval> x y width height` | On every frame that is a multiple of the interval, writes one `AUTOTEST harvload` line per harvester (frame, object number, type, bails it carries) and one `AUTOTEST harvore` line for the block of cells (frame, cells holding tiberium, their bails and their credit value). An interval of 0 stops the lines. The gamemd comparison harness reads the same fields from Yuri's Revenge, so keep their order and units |
| `sell <x> <y>` | Starts selling the player's structure on that cell, as the sell cursor's click does |
| `wpcell <n>` | Writes the cell of the map's waypoint `n` and the structure standing on it, or that the waypoint is not set |
| `wpset <n> <x> <y>` | Places the map's waypoint `n` on that cell, as a map's `[Waypoints]` entry does, for any number including those past 701; `x` of -1 removes it |
| `spyon <House> x y` | Runs the effect of a spy from the named house entering the structure on that cell (`BuildingClass::Spied_By`): the house's country gains the structure's spied view, as a spy's entry gives it. The spy's walk in is not part of the step. `#<n>` and spawn names resolve as in `houseunit` |
| `infiltrate barracks\|warfactory` | Marks the player's house as having spied on that building, so its new trainable infantry or units start as veterans |
| `occupy <TypeID> x y` | Puts the player's first infantry of that type inside the structure on that cell, without walking there |
| `shield <TypeID>` | Writes each building of that type, whoever owns it, with whether it is under the Iron Curtain and the Force Shield, the shield tint flag, whether its body draws with the shield tint, and each animation with its drawer (`shield`, `scheme`, `other` or `none`) and brightness |
| `radar <TypeID>` | Writes each of the player's objects of that type with whether it is in limbo, whether the radar tracks it, whether the player has discovered it, and its radar pixel |
| `own <TypeID> x y` | Puts an object of the type on that cell, owned by the player. A building is not placed when the game's placement check (`Legal_Placement`, the check `placeat` uses) fails for its foundation and a structure stands on one of the foundation's cells. The log then gets `refused: footprint overlaps <TYPE> at x,y`, where `x,y` is the first foundation cell that holds a structure. A building blocked only by a unit or by terrain, a building whose type has `PlaceAnywhere`, and every unit, infantry or aircraft is placed if its origin cell accepts it, with no check on the rest of its foundation. An upgrade type (one with `PowersUpBuilding`) given on a cell of a structure it powers up is installed in that structure. `spawn`, `grantunit`, `houseunit`, `neutral` and `enemy` apply the same rule |
| `neutral <TypeID> x y` | Puts an object of the type on that cell, owned by the house of the Civilian side, as `own` does for the player |
| `enemy <TypeID> x y` | Puts an object of the type on that cell, owned by the first computer house with a construction yard that the player is not allied with, as `own` does for the player |
| `disguiseas <TypeID> <house>` | Every computer soldier of that type disguises as the player's AlliedDisguise soldier, copying the house at that position in the house list. The log gets whether the player's house is allied with the copied house, whether the soldier's owner is, and whether the soldier fools the player's house in `InfantryClass::Is_Disguised_As` and `TechnoClass::Looks_Friendly_To` |
| `ewall <OverlayType> x y` | Builds a section of that wall on that cell, owned by the computer house `enemy` picks. It logs the overlay index and owner, or `no such overlay` or `no computer house`. The `wall` command makes the same section owned by the player |
| `spy <TypeID> x y` | Gives the player-controlled objects of that type (see `select`) the capture order a click on the structure on that cell gives, so a spy walks in and infiltrates it |
| `terrain x y` | Logs the land type of that cell (2 is water, 6 is beach), whether it is a shore piece and whether it holds any water |
| `rank <TypeID> <0\|1\|2>` | Makes every object of that type, whoever owns it, rookie, veteran or elite |
| `veterancy <TypeID>` | Writes the rules' `VeteranRatio` and `VeteranCap`, the player's score, then each object of that type with its rank, experience and cost |
| `crate <Powerup> x y` | Puts a crate that holds that powerup, named as in the crate list (`money`, `unit`, `heal`, `cloak`, `explosion`, `napalm`, `squad`, `darkness`, `reveal`, `armor`, `speed`, `firepower`, `icbm`, `invuln`, `veteran`, `ion`, `gas`, `tiberium` or `pod`), on the nearest free cell to the cell |
| `crateat <Powerup> x y` | Sets that cell's overlay to the wood crate holding the powerup, on any land, as a map's overlay does, and writes the cell's land type |
| `cratecensus <count>` | Places that many random crates, as the map start and the crate timers do, then writes each crate on the map (`crate at x,y land <type> overlay <name>`) and the number placed and found. A crate on water has the water crate overlay, and none lies on a cell that already held an overlay |
| `hurtany <TypeID> <percent> [player\|ally\|enemy\|<HouseID>]` | Sets the strength of every object of that type on the map to that share of its maximum (at least 1). Without the optional word it affects every house; `player` limits it to the player's own objects, `ally` to the player's and its allies', `enemy` to every other house, a house ID to that house. A script that escorts an object of a computer house repeats it to keep that object alive |
| `hurtat x y <percent>` | Sets the strength of every object on that cell, whoever owns it, to that share of its maximum (at least 1), with no attacker, and writes each one's new strength |
| `warpout <TypeID> <0|1>` | Sets or clears the warping-out flag of the player's objects of that type, without a warp effect |
| `unload <x> <y>` | Starts the unload mission of the player's structure on that cell. A vehicle on a cell with no structure unloads its passengers instead |
| `repairon <TypeID>` | Turns repair on for the player's structures of that type. Unlike a click with the repair cursor, which toggles repair, a structure already repairing keeps repairing. The REPAIR event runs one queue step later, so two `repairon` steps in one frame turn repair off again |
| `credits <amount>` | Sets the player's available money to that amount, ore in storage included, and writes it. Changes this copy only |
| `levellight <TypeID>` | Writes the light of each object of that type: that of its cell, and the one that its height gives an aircraft or jumpjet with `AircraftLevelLightMultiplier` or `JumpjetLevelLightMultiplier` |
| `weeds <amount>` | Gives the player that many weeds, as a weed eater that unloads does, and writes how many are stored then. Changes this copy only |
| `poweroff <TypeID>` | Turns off the player's structures of that type, as a click with the power cursor does |
| `rally <TypeID> x y` | Sets the rally point of the player's structures of that type to the cell, without the nearby-cell search an Alt-click makes |
| `census cells` | Writes the eight tiberium cells nearest the player's first building, nearest first, with their squared distance in cells |
| `census cells <x> <y>` | Writes the 32 tiberium cells nearest cell x,y instead |
| `census ore` | Writes, for each tiberium type, the cells holding it with their total density and credit value, how many of them can still grow or spread, and the lengths of its growth and spread queues. `census` writes the houses instead: each house's money, power, buildings, units, infantry and aircraft, and for each computer house its difficulty, the resource gatherers it counts, the ones actually on the map and the slave miners among them, the destinations it owns (slave miners included), the factories it has by type, and the units, infantry, aircraft and structures it has finished producing so far |
| `buildtrace <0\|1>` | Logs, as BUILDTRACE lines, each structure a computer house starts building from its base plan and the cell where it places a finished one. A finished structure that is blocked gets a line with its cell, the house's yard and its starting cell, and one line for each foundation cell that holds something |
| `takeover` | Hands the player's house to the computer, with the event that a player who leaves a network match sends |
| `basenodecell <TypeID> x y` | Gives each unbuilt node of that structure in the base plan of the computer house `enemy` picks the cell `x,y`, as a structure that was built there and lost leaves it |
| `rallyclick <TypeID> x y` | Gives the player's structures of that type the rally click of an Alt-click on the ground, with the nearby-cell search |
| `rallyof <TypeID>` | Writes the rally point (archive target) of each of the player's structures of that type, as the cell it names, or `-1,-1` when none is set |
| `spots <TypeID>` | Writes each live object of that type, whoever owns it, with its cell, the sub-cell spot its coordinate falls in (`CellClass::Spot_Index`), its lepton offset inside the cell and its mission. Then `overlapping` counts the pairs within 32 leptons of each other, which is what two objects sharing a spot looks like |
| `pickable <TypeID>` | Writes each object of that type the player owns, with whether the clickable list holds it and, when it does, the window pixel its entry is drawn at (`window x,y`, or `-1,-1` when it is not listed). The list is the one the last render built |
| `pickat x y` | Writes the object a left click at that window pixel would pick from the clickable list and the cell under it, without selecting anything |
| `cellpixel x y` | Writes the window pixel of the centre of that cell under the current view, for a `windowclick` step |
| `previewcell x y` | Writes the overlay on that cell with its `RadarColor`, and the two pixels the cell gets on a map preview drawn now |
| `radarcell x y` | Writes the overlay on that cell, its overlay data, and the colour the in-game radar gives the cell |
| `radarscan red green blue` | Counts the cells whose radar colour is that colour and lists the first 40 with their tile and overlay |
| `overlayradarcolors` | Writes each overlay type that sets a `RadarColor`, and how many do |
| `shroudholes <name>` | Writes `AUTOTEST shroudholes <name> shrouded N open M corners ...`: the cells of the map view in solid shroud (the cell and those of its eight neighbours that are on the map fully shrouded for the player), how many of them show ground in the tile layer through their corners or across the seams with their neighbours, and the cells under the view's top corners. A second line gives the part of the view the open cells lie in. It reads the tile layer as the last draw left it, so it finds shroud missing from a full draw as well as from a scrolled strip, which `windowcompare` cannot. See `tests/autotest/shroud-edge-strip.txt` and `shroud-edges-sov04.txt` |
| `dirtyarea <x> <y> <w> <h>` | Asks for that rectangle of the map view, in view pixels as the last drawn frame placed it, to be redrawn into the tile layer, as a change to the ground there does, and writes `AUTOTEST   dirtyarea x,y WxH`. A scroll in the same frame moves the rectangle with the picture. See `tests/autotest/fade-jump-dirty.txt` |
| `tilecheck [tile ...]` | Writes how the loaded map's tiles stand: the cells of the playing area, how many hold a tile type with no artwork (`imageless`), how many the map lets ice grow on (`ice-flagged`), whether the theater's ice behavior is on (`ice-behavior`) and how many tile types the theater has. Each tile number after the command also gets a line with the count of cells that hold it |
| `settile x y tile [ice]` | Gives the cell that tile with sub-tile 0 and works its attributes out again. With `ice`, the cell is also one the map lets ice grow on |
| `windowdouble x y` | A left click at that window pixel, as `windowclick` gives it, but its press carries `Clicks` 2: the second click of a quick pair, as SDL reports it |
| `hudclick <part> [right] [across down]` | A click through the game window at a `panelparts` part or a command bar button (`command-<Name>`), at its centre or at the given percentages of its box, so the panel's document takes it with `HudFramework=yes` and the gadget with it off. `right` clicks the right button. The log gets the frame pixel, or `no such part` |
| `debugconsole <open\|close\|toggle\|tab N\|move X Y\|status>` | Works the debug console window as its key and buttons do, and logs `debugconsole <step> open <0\|1> tab <n> at <x>,<y> mode <0\|1>`: whether it is open, the tab, its place in frame pixels (-1,-1 before it is first placed) and whether Debug mode counts as on. It opens only with Debug mode on, so a run without `DebugMode=yes` or in a network game logs `open 0`. The window's parts are `debug-<id>` parts for `hudclick` and `hudmove`: `debug-tab-<n>`, `debug-item-<action id>`, `debug-minus-<id>`, `debug-plus-<id>`, `debug-choice-<id>-<value>`, `debug-entry-<id>`, `debug-cam<slot>`, `debug-search`, `debug-page-prev`, `debug-page-next`, `debug-ai-build-<n>`, `debug-ai-attack-<n>`, `debug-ai-give-<n>`, `debug-aistop`, `debug-reset`, `debug-yes`, `debug-no` and `debug-close` |
| `debugview` | Logs what the debug console shows on its tab: each row as `<group> / <id> <kind> <state> value <n>`, the list rows as `list <page> slot <n> id <n> <name> / <detail>`, the search box as `search '<text>' typing <0\|1>`, and the footer with the pending question and the damage multiplier |
| `debugparts` | Logs each part of the debug console, as `debugpart <id> <x>,<y> <w>x<h>` in frame pixels |
| `hudmove <part> [across down]` | Moves the pointer to a part as `hudclick` does, without a click, for a hover over the panel. The log gets the frame pixel, or `no such part` |
| `cameradir` | Writes `cameradir <x> <y>`, the sign (-1, 0 or 1) of how far the view moved on each axis since the last `cameradir` step. Use it where the distance depends on the clock, as edge scrolling's does |
| `windowrightclick x y` | A right click at that window pixel, taken from the window the way `windowclick` takes its left click |
| `tooltips` | Writes each tooltip region the manager holds, in the order they were added, as `tooltips id <gadget> region <x,y WxH> text '<text>'`, then `tooltips <count>` |
| `sidebarstate` | Writes the sidebar's tab shown, the cameo slots the panel shows, whether the radar exists, is active and is in tactical mode, and the credits readout's shown and wanted values, then one line per strip: its cameo count, top cameo index, slide offset, whether it is scrolling or building, its flashing cameo (`4294967295` for none) and whether its tab and its two arrows are disabled |
| `powerbar` | Writes the green, yellow and red pips the power bar shows, then the player's power and drain. The pips step toward their level on the system clock, so a test reads them well after the power last changed |
| `commandbutton <Name>` | A left click at the centre of the command bar's button with that `ButtonList` name (`Beacon`, `Stop` and so on), at the same window pixel it covers in a window the size of the frame. The log gets the pixel, or `not shown` when the bar has no such button |
| `animemissive <TypeID>` | Writes each live animation of that type with whether an AttachEffect shows it, whether its type has an `Emissive=` key, and the emissive mask strength its picture takes before translucency scales it |
| `animkeys <TypeID>` | Writes what the Phobos keys of an animation type come to for each live animation of it: whether the player sees it, its translucency, the object that made it, its layer, the pixels its picture is moved by, its height above the ground and whether `HideIfNoOre` hides it and the color scheme it is drawn with, or -1 |
| `animon <AnimTypeID> x y\|<TypeID>` | Puts an animation on the object on that cell, or on the first object of that type, made and owned by it |
| `animpalette <TypeID>` | Writes each live animation of that type with its `CustomPalette` key, whether the palette file was found, whether an AttachEffect or a cell holds it, and whether it draws through the palette's converter |
| `voxelfile <NAME.VXL>` | Loads the voxel file the way a unit type does and writes one line per layer with its size and its number of voxels. With `StockArtFixes=yes`, `LTNKBARL.VXL` layer 0 has 0 voxels instead of 178 (`tests/autotest/lasher-barrel-fix.txt`) |
| `buildingpalette <TypeID> x y` | Writes the building of that type on that cell with its art `Palette` key, the palette file that key names in this theater, and whether it draws through that palette, the terrain palette or its house colour scheme (`palette`, `terrain`, `house`). It writes `no building` when the cell holds none or one of another type |
| `objectpalette <TypeID>` | Writes each infantryman, vehicle and aircraft of that type with its house, its art `Palette` key, whether it draws through that palette in its own house's colour (`palette` or `other`), the light levels of that colour's scheme, and whether another colour gets a drawer of its own (`apart`) or the same one (`shared`) |
| `lasers` | Writes one `laser` line for each live laser beam: whether it is drawn as a house colored beam, its line count, whether it is drawn as a supported beam, and its inner color |
| `beams` | Writes the emissive mask strength of each live electric bolt and laser beam, one `beam` line each, and nothing while there are none |
| `beacon place x y` | Queues a beacon for the player on that cell, as a click in beacon mode does. In a network game the other copies place it too |
| `beacon select x y` | Selects the beacon within 128 leptons of that cell's centre, or writes that none is there. Clears the unit selection |
| `beacon delete` | Queues the removal of the selected beacon when the player owns it, as the Delete command does |
| `beacon list` | Writes each beacon with its house, slot, cell, whether the player sees it, whether it is selected and its text |
| `beacontext <text>` | Queues the text for the player's selected beacon, as a message typed on a selected beacon does |
| `defeat <house>` | Runs the defeat a house gets once it has nothing left, on that house: its forces are destroyed, then MPlayer_Defeated runs. The house is named as the waits name one; `player` is the local player. Every copy of a network game must run it on the same frame |
| `giveup` | Sends the event that the player's surrender sends in a network game. The debug log then has a `Game end: <house> die` line and, once the house is destroyed, a `Game end: <house> defeated` line, each with its frame |
| `observer [<0\|1>]` | With a number, sets Session.ObiWan first. Writes the local player's defeat, watching, whole-map and Session.ObiWan state, its owned objects, the houses still playing, its selection and the beacon and planning modes |
| `huddrag <part> <x%> <y%> <to x%> <to y%> [hold]` | Presses the left button on a part of the interface, as `hudclick` does, moves the pointer to the second point and lets go there, or with `hold` keeps the button down until the next `hudclick` or `huddrag`. `timeline` is the track of a replay's timeline |
| `replayskip <seconds>\|to <time>\|cancel\|state\|forget\|pass <n>` | Skips that many seconds in a replay, back for a negative number, or to a time of the match written as `12` (minutes), `12:30` or `1:02:05`, as the spectator interface does; `cancel` stops the skip and `state` changes nothing. `forget` drops the snapshots a replay goes back to, so the next step back starts the match again, and `pass` lets the run go on that many times when the recording ends. After a step back the next steps run at the earlier frame. Writes `replayskip <argument> frame <n> clock <time> of <end> skipping <0\|1> paused <0\|1> label '<text>'` and `taken` or `refused: <reason>`. The replay itself logs `REPLAY skip from frame <n> to <n>` and how each skip ended |
| `watchpage <name>` | Shows a page of the spectator's table (`None`, `Basic`, `Economy`, `Combat` or `Army`), as its picker does, and writes `watchpage <name> shown`, or `refused` for a person who does not watch |
| `watchview <number>` or `watchview whole` | Shows a spectator the view of a player, counted from 0 in the order of the table, or the whole map, and writes `watchview <country> shown, N cells in view`, or `refused` |
| `watchmenu <pages\|views\|none>` | Opens the page list or the view list of the spectator interface, or closes both |
| `watchscroll <rows>` | Scrolls the spectator's table by that many rows and writes the first row shown |
| `watchstats` | Reads the spectator's figures afresh and writes whether this machine watches the match, the match clock, every figure of every page for each player, the value selected of each owner and the card |
| `modes` | Writes the repair, sell, power, waypoint and beacon placement flags and the targeting flag as 0 or 1, then the object pending placement |
| `sidebarbuttons` | Writes, for the sidebar's repair, sell, power, beacon and options buttons, whether each is on the screen's button list (`listed`) and its position |
| `cell <x> <y>` | Writes the cell's map state, then its building and its occupier. `gap` is 1 when a working gap generator covers the cell for the local player, whether or not a unit has uncovered it (`mapped`) |
| `shroudhash` | Writes, for each human house, how many cells it has mapped and fog-mapped, whether it sees the whole map through a spy satellite or a reveal (`visionary`), and a checksum of its shroud and fog over the map. Every copy of a network game must write the same lines |
| `reveal [House]` | Uncovers the whole map, shroud and fog, for the player, or for the named house (`#<n>` and spawn names resolve as in `houseunit`). In a network game every copy must run it |
| `gapcells <x> <y> <radius>` | Counts the cells within `radius` cells of that cell on each axis that are open and covered for the local player, those under a gap generator that shrouds the player (`gap`), and those the radar dims because a gap of the player's side covers them (`dimmed`) |
| `offmapcell [contents]` | Writes the location game logic left the shared off-map cell at (see [Camera](#camera)), or with `contents` the smudge, the overlay and the bridge mark on that cell |
| `log <text>` | Writes the whole text to the debug log, as `AUTOTEST frame N: log <text>` |
| `rule <Name> <value>` | Changes a rule for the rest of the run: `CanDetonateTimeBomb` (0 or 1), `BallisticScatter` (leptons), `AircraftWaypointReload` (0 or 1) and `PathUnrestrictedFallback` (0 or 1). Any other name logs `unknown` and changes nothing |
| `rulevalue <key>` | Logs a value of the rules in force: `TiberiumSpreadFix`, `EffectsOverBuildings` or `KeepMoviesPlaying` |
| `iniwait` | Waits until the INI checks that run in the background with `[IniCheck] BackgroundInTests=yes` have ended ([INICHECK.md](INICHECK.md#in-the-game)) |
| `attackmovecell <TypeID> x y` | The player's soldiers and vehicles of that type attack-move to the cell, as a click on the ground with the attack-move command armed does. A cell no unit can reach leaves them where they stand |
| `attackmoveobject <TypeID> x y` | The player's soldiers and vehicles of that type attack-move onto the object on that cell, so the order keeps the object itself as its destination (a click on the ground gives a cell) |
| `strike <TypeID> x y` | The player-controlled objects of that type (see `select`) attack the object on that cell |
| `settarget <TypeID> x y [computer] [attack|hunt] [terrain]` | Gives the player's objects of that type the object on that cell as a target, with `Assign_Target`. With `attack`, they also get the attack mission, which a computer's soldier turns into a capture (see `InfantryClass::Mission_Attack`); With `hunt`, they get the hunt mission instead (`InfantryClass::Mission_Hunt`); otherwise the mission is not changed. With `computer`, the objects of that type that neither the player nor an ally owns get it instead. With `terrain`, the target is the terrain object on the cell, such as a tree, in place of a unit or structure. It writes the target's type or `(none)` |
| `threat <TypeID> [computer]` | Writes the target each of the player's objects of that type picks for itself, from the map-wide `Greatest_Threat` scan with no threat bits set (the scan a hunting or idle soldier makes): the object's cell, then the target's type and cell, or `(none)`. With `computer`, the objects of that type that neither the player nor an ally owns are asked instead |
| `team <TeamTypeID> [plane]` | Makes a team of that type for the first computer house and adds its free units. With `plane`, it adds the house's first free aircraft instead, with `Team::Add`, which keeps the aircraft's mission and target (`TeamClass::Recruit` clears the target) |
| `seat <House>` | The steps from here on act as the person of that house, such as `#1`, and `seat player` goes back to the first one. For a match with several people at one machine: `PeopleHere=yes` in the launch file's `[Settings]` section seats the people of its `[Other1]` to `[Other7]` sections here, with no network. The game reads it only under `-AUTOTEST` |
| `strikeobj <TypeID> x y [radius] [land\|naval\|all] [AttackerTypeID]` | The player's armed units and infantry attack the nearest live object of that type within `radius` cells (default 3) of the cell. The target is chosen when the line runs, so a target that has moved is still found; the units keep it until it dies or leaves the map. `land` orders only units that are not ships, `naval` only ships, and `all` (the default) every armed unit. With an `AttackerTypeID`, only the objects of that type attack, aircraft included, whether they belong to the player or to a house the map marks `PlayerControl=yes`. A `<TypeID>` of `*` stands for any type that is not `Insignificant`, `DontScore` or `Immune`, the objects the destroyed-house events count and an attack can hurt, and for any structure with soldiers in it |
| `groupmove <TypeID\|*> x y radius tx ty [control]` | The player's soldiers, vehicles and aircraft of that type (`*` for any) within `radius` cells of x,y get a move to tx,ty. With `control`, those of a house the map marks `PlayerControl=yes` get it too |
| `groupstrike <TypeID\|*> x y radius <TargetTypeID\|*> [reach]` | The player's armed objects of that type within `radius` cells of x,y each attack the nearest enemy of the target type within `reach` cells of themselves (default 12), a different one each while there are enough. With a target of `*`, each attacks the nearest enemy it has a weapon for, of the objects a `strikeobj *` counts, and one that others attack already counts as four cells farther away for each of them. One that already attacks such a target keeps it, and one that controls an object of the target type keeps it |
| `treehit <Warhead> x y` | Hits the terrain object on that cell with 100 points of damage from the warhead, with no firer, and writes its strength before and after |
| `trees` | Writes every terrain object on the map with its cell, strength, armor and whether it is immune, and the overlay index on its cell |
| `randommap` | Writes the scenario's ambient light, current ambient light, red, green and blue tints, ground and level light and ion storm ambient light, then the number of trees (terrain objects whose type name starts with `TREE`), the number of other terrain objects, the number of `GALITE` lamps, and how many more trees the generator's woods could have planted under the `MaxTrees` limit, then the checksum of the `RMGMD.INI` settings and the rules checksum that includes it. Use it after a random map is generated |
| `terrainat <TerrainType> x y` | Places a terrain object of that type on the cell, as the scenario reader does, and writes whether it stands there |
| `terrainstate x y` | Writes the strength, drawn frame, crumbling flag and occupied spots of the terrain object on that cell, and the cell's radar colour |
| `oreslopes` | Writes whether each kind of ore is allowed on slopes and the first of its slope pictures, then, for level ground and for each of the four straight slopes, the number of cells, of cells whose tile allows ore, of cells that take new ore and of cells that hold some |
| `overlaypack <format> <TypeID> x y` | Puts that overlay on the cell, writes the overlay layer as a scenario with that `NewINIFormat` keeps it, empties the layer of the map and reads it back, then logs the type number that came back, how many cells had an overlay and how many came back different |
| `messageboard [trigger <text>\|toggle\|wheel <lines>]` | Shows a text as the Text Trigger action does, opens or closes the board of mission texts, or turns the wheel over it, then writes how many lines the board shows and keeps, whether it is open, how far it is scrolled, its box and the lines shown |
| `terrainonore <TerrainType>` | Places a terrain object of that type on the first ore or gem cell without one, and writes the cell's overlay index before and after, to show whether the object cleared the ore. The object is placed as the scenario reader places it |
| `waitcell <TypeID> <x> <y> [radius] [timeout]` | Pauses the script until one of the player's objects of that type is within `radius` cells of the cell (default 2), measured as a straight line. Objects not on the map do not count. See [Waiting for conditions](#waiting-for-conditions) |
| `waittrigger <TriggerID or name> [timeout]` | Pauses the script until that trigger has sprung at least once. `runtrigger` and `trigaction` carry out actions without a spring, so they do not count |
| `waitowns <House> <TypeID> <count> [timeout]` | Pauses the script until at least `count` objects of the type that the house owns are on the map, or, with a count of 0, until none are. A structure still in production does not count, and neither does an object in limbo. An upgrade counts once it is on a structure. `player` names the player, and an underscore stands for a space |
| `reinforce <TeamType> [<x> <y> [chrono]]` | Brings that team type on as a reinforcement for the player. With a cell, it makes waypoint 90 that cell and brings the team there; the word `chrono` brings it by chronoshift as trigger action 107 does |
| `waitlog <timeout> <text>` | Pauses the script until the game writes a line with that text: one of its own `AUTOTEST` lines, such as an `aireason` line of the Advanced Computer AI, or a `loss` line after `losslog 1`. The text is the rest of the line and counts only from the moment the wait begins. The lines the script's steps write do not count |
| `waitlocal <index> <0\|1> [timeout]` | Pauses the script until that scenario local variable has that value |
| `every <interval> <step>` | Runs that step on the line's frame and again after every `interval` frames until the game ends, also while the script waits. `every 60 place HTNK` and `every 60 produce HTNK` keep a factory busy during a long attack. A wait step cannot be repeated. `every off` ends all of them |
| `waitgone <TypeID> <x> <y> [radius] [timeout]` | Pauses the script until no object of that type that `strikeobj` could pick, one owned by a house that is not the player or its ally, is within `radius` cells of the cell (default 3). A script can strike a target and wait for it to die before giving the next order |
| `waitreplay [timeout]` | Pauses the script until the match on screen is a replay that has reached this line's frame. A `-Menus` script can so record a match, leave it, play the recording from the Replays list and go on with the frame steps there |
| `waitgame [timeout]` | Pauses the script until another game starts in the same run. The lines after it count from the start of that game, so a `-Menus` script can play two games and look at the first frames of the second |
| `triggerlog <0\|1>` | With `1`, writes `AUTOTEST trigger fired frame N: <ID> <name> house <house>` each time a trigger springs. The log stops naming a trigger after its first 10,000 springs, so a trigger that springs on every frame does not fill the log file |
| `triggercoverage` | Writes each trigger type in the scenario with how many times it has sprung since the run started, then the types that never sprung. A long list runs over several lines, the later ones marked `(continued)` |
| `modsig [text]` | Writes the mods in force as a join request carries them: each folder name with a hash of its `mod.ini` and overlay files. With a signature as text, which is another machine's, also writes whether a host with these mods would take that machine in, and how the mods differ |
| `ranking` | Writes the scenario's par times for easy, normal and hard in seconds, the elapsed mission time in seconds and the four rank labels, so a save and load can be checked for the values the score screen uses |
| `skipscore` | A won multiplayer or skirmish game passes over its score screen, as `SkipScoreScreen=yes` in a launch file does |
| `stall <ms>` | Holds the main thread for that long without pumping messages, so the hang watchdog reports it with the thread's call stack. The menu scripts have a `ui stall <ms>` step with the same effect |
| `stallbusy <ms>` | Holds the main thread like `stall`, while it and three helper threads allocate memory and load a module without a pause. The watchdog's report must be written and the game must go on, although some thread nearly always holds the lock of the heap or the loader. It goes on past `<ms>` until the report is finished, for two minutes at most, so a busy PC does not change the log |
| `loadstall <ms> <tail ms>` | Holds the main thread for `<ms>` under a scenario load's allowance, as a load that pumps no messages does, then for `<tail ms>` more without it. The watchdog counts the end of a load as a pump, so with `HangSeconds` below the load's time it reports no hang while the tail is shorter than `HangSeconds` |
| `exitstall <ms>` | Holds the end of the process, after everything is shut down, for that long, so a test can see that the hang watchdog no longer watches |
| `tilecells` | Writes the cells the tile layer has drawn since the game started and the cells since the last `tilecells` step. See `tests/autotest/first-frame-cells.txt` |
| `cameopress <TypeID> <left\|right>` | Presses the type's visible sidebar cameo as a left or right click does, through the cameo's own action. With Shift held by `hold`, a left press queues [`ShiftQueueCount`](../manual/content/keys/shiftqueuecount--client-settings.md) units. A right press on a unit that is building suspends it; the next one abandons every unit of the type, as a Shift-right-click does. A superweapon's ID presses that weapon's cameo |
| `queuestate <TypeID>` | Writes how many of the type the player's factory holds, in production and queued, how many are queued behind it, and the player's credits |
| `rounding <near\|chop\|up\|down\|drift>` | Sets the game thread's rounding mode for the rest of the run, so one copy of a network test can play in a different mode from the others. `drift` sets nearest once and lets the next frame put the mode back, as it does when a driver changes it. The game starts in round toward zero, logged as `Rounding mode at frame 0` with `(toward zero)`, and a later change is logged as `Rounding mode changed` |
| `quit` | Ends the process |
| `options` | opens the options menu, as Escape does during play |
| `scatter <TypeID> x y [forced] [nokidding]` | calls Scatter on each live soldier or vehicle of that type, whoever owns it, with the threat at the centre of the cell (x -1 for no threat), then writes its cell and sub-cell position (for a vehicle its cell, and whether it stood on a Teleport locomotor, was deployed and had power), the destination it was given and how many numbers the game's random generator handed out |
| `cameos` | writes each sidebar strip's cameos in order, with the type and whether the player can build it now |
| `clickcameo <TypeID>` | Left-clicks the type's visible cameo, which starts, resumes or places its production as a click does; the Shift state the script holds applies |
| `prereqs <TypeID>` | writes the prerequisites the type lists, then each type whose Prerequisite list names it |
| `bridge x y` | writes a cell's bridge tile, overlay, deck and under-bridge flags |
| `bridgecensus` | writes each bridge deck overlay on the map with its flags, then how many high and railway decks are flagged, and how many low-bridge and concrete-bridge overlays there are, and the cell of each concrete-bridge overlay |
| `bridgearea x y` | writes the bridge tile, overlay and flags of each cell within four cells of x,y |
| `wallcensus` | writes each overlay type the rules mark as a wall, with the wall overlays the scenario's OverlayPack names (outside the radar counted apart) and the ones the loaded map holds, and whether the type has an image and a cell animation |
| `clearwalls [OverlayType]` | destroys every wall overlay of that type on the map, or every wall when no type is given, as shells would, and writes `clearwalls <type>: <n> cells`. A test uses it to take away the walls a mission leaves between a soldier and its goal |
| `repairbridge x y` | writes what MapClass::Can_Repair_Bridge says about the cell |
| `bridgehit x y` | damages the bridge on the cell as a weapon impact does (MapClass::Damage_Bridge) and writes whether a span came down |
| `bridgehut x y` | brings the bridge near the cell down as a bridge repair hut's C4 does (MapClass::Destroy_Bridge_At) |
| `bridgedecks x0 x1 y` | writes how many high bridge deck overlays are left on row y from x0 to x1 |
| `detonate <Warhead>[:damage][@<FirerTypeID>] x y [area\|leptons]` | sets the warhead off on the cell at the object there, as the burst of a projectile of the first object of the firer's type on the map does, or with no firer; 100 damage without a number. `area` deals its area damage only, and a number raises the burst by that many leptons |
| `blast <Warhead\|ion>[:damage] x y [deck]` | explodes the warhead on the cell as a weapon impact does (Explosion_Damage), at floor height, with that damage at ground zero (1000 without one); a wood low bridge there takes one hit. With `deck` the blast is at the height of a high bridge's deck on that cell |
| `concretehit x y` | damages the concrete low bridge on the cell as a weapon impact does (MapClass::Damage_Concrete_Bridge) and writes whether a span came down |
| `bridgefix x y` | repairs the bridge near the cell as an engineer at a repair hut does (MapClass::Repair_Concrete_Bridge, which falls back to Repair_Bridge) and writes the cell |
| `passable x y` | writes whether a foot or tracked unit can move onto the cell, and the overlay of the cell |
| `targetaction <AttackerTypeID> <TargetTypeID>` | writes the action the player's first object of the attacker type gets over the first live enemy object of the target type, with that target's height, whether it is in the air, and whether the attacker's chosen weapon can fire at it |
| `enemymove <TypeID> x y` | orders the first foot object of that type that the player does not own to move to that cell |
| `enemystrike <TypeID> x y` | orders the first computer-owned object of that type to attack what stands on that cell |
| `hutaction <TypeID> x y` | writes the action the player's object of that type gets over the building on that cell, the object path a mouse-over takes |
| `hutclick <TypeID> x y` | clicks the building on that cell with the player's object of that type, through the object path a real click takes |
| `hutc4 x y` | writes the C4 state of the building on that cell: whether a charge is on it, its countdown and strength |
| `c4watch <frames> x y` | follows the building on that cell for that many frames: writes its charge's placement, countdown and strength changes, and its destruction with the saboteur's experience and the player's money and points |
| `click x y` | queues a left click at that screen position |
| `windowmove x y` | moves the pointer to that window pixel, which the hover and placement code reads |
| `windowwheel x y notches` | moves the pointer to that window pixel and turns the wheel there, up for a positive count and down for a negative one, taken from the window as a player's wheel is |
| `windowresize w h` | gives the game window a client area of that size, as dragging its frame does |
| `key <Key> [ctrl\|shift\|alt]` | presses and releases that key on the keyboard queue, skipping the interface; the key is a letter or digit, or a virtual-key code in decimal (one character is read as a letter or digit, so Tab is written 09); the modifier words hold that key with the modifier |
| `release <Key> [ctrl\|shift\|alt]` | lets go of a key a hold step left down; Keyboard->Down stays false in autotests, so the held state is the queue's |
| `winkey <Key> [ctrl\|shift\|alt]` | presses and releases that key through the game window, so the interface sees it first as it does a player's key; a one-character name is read as a letter or digit, so Backspace is written 08 |
| `binding <Key> [Double\|Hold\|Held]` | writes the command the key's binding of that trigger runs, with the modifier words |
| `camera` | writes the tactical position the view is centred on, in leptons |
| `wintype <text>` | types the text through the game window, one character at a time, each as a press, its text event and a release |
| `alliance <house>` | queues the alliance toggle for the house with that index, so every copy of a match makes it on one frame. The line says when the game will refuse the alliance, such as with the last enemy, or gives no message for it |
| `tab` | writes the sidebar tab shown, how many items each tab lists, and the object pending placement |
| `placement` | writes the object pending placement, the cell its cursor is on, how many cells of its footprint are marked, and whether the pointer is over the tactical view and over the map |
| `placementmarks` | writes whether the placement squares are drawn flat and at which height level, then for each marked cell of the footprint its own height and slope and the height level its square is drawn at |
| `windowpress x y` | moves the pointer to that window pixel and presses the left button there, as the start of a drag does |
| `windowrelease x y` | moves the pointer to that window pixel and releases the left button there, as the end of a drag does |
| `windowcell <click\|press\|move\|release> x y [dx dy]` | `windowclick`, `windowpress`, `windowmove` or `windowrelease` at the window pixel of the centre of that cell under the current view, moved by dx dy window pixels. The pixel is read when the step runs, so a script follows the cell through a zoom or a scroll, and in a window larger than the frame it is the pixel the frame pixel covers |
| `windowobject <TypeID>` | `windowclick` on the first object of that type the player owns, at the window pixel `pickable` gives for it, and writes the pixel. Infantry stand on a spot of their cell that depends on the seed |
| `face <dir256> x y` | turns the body and turret of the player's objects on that cell to the 256-step facing (0 is north) |
| `turretface <dir256> x y` | turns only the turret of the player's objects on that cell to the 256-step facing |
| `voxelshade <type>` | writes the shade each normal of that voxel normal table gets under the live light, diffuse alone and with a specular highlight |
| `cover x y` | writes how many buildings screen that cell and whether it counts as covered |
| `hiddenmarker <mode>` | 0 hides the hidden-object marker, 1 shows it, 2 shows brackets in place of the Behind animation |
| `typesounds <TypeID>` | writes the sound numbers the type's create and transport sounds resolved to |
| `maps` | writes every XMP multiplayer map the file system finds |
| `cratesounds` | writes the sound numbers the crate pickup sounds resolved to |
| `elite <TypeID>` | makes the player's objects of that type elite |
| `canrepair x y` | writes whether the structure on that cell can be repaired with the repair cursor |
| `overpower x y` | writes how many objects charge the structure on that cell and whether it is overpowered |
| `ruleanims` | writes the animations some rules settings resolved to |
| `cloakcell <x> <y>` | writes `cloaked 1` when a cloak generator of the player's house marks that cell, else `cloaked 0` |
| `canfire <TypeID> x y` | writes whether the player's object of that type could fire its primary weapon at the object on that cell now, and why not, then the weapon it would choose and whether that one could fire |
| `weapons <TypeID>` | writes each weapon slot of the type with its bullet's AA and AG flags and range |
| `weaponrange <TypeID>` | asks the type for the normal and elite weapon of the slot indexes -1000000, -1, 0, 126, 127 and 1000000, and logs for each whether the answer is a slot of its list and which weapon it holds. An index outside the list must answer "outside the list, weapon none". See `tests/autotest/weapon-index-range.txt` |
| `waypoint <any> x y` | places a waypoint on the cell on the selected path, as a click in waypoint mode does |
| `wpsend <any> x y` | gives the selected objects the follow-path order a click on the waypoint at the cell gives |
| `wpstate <TypeID>` | writes each aircraft of the type, whoever owns it, with its cell, height above ground, mission and status, ammo, the waypoint path and next waypoint it follows, whether it moves, and its radio contact |
| `airborne <TypeID>` | writes each object of the type with its height above ground, whether it is in the air, its render layer, and whether the ground or bridge occupier chain of its cell holds it |
| `rocket <TypeID>` | writes each foot object of the type with its coordinate in leptons, its height above ground, its flat and vertical distance to the destination its locomotor flies to, and whether that locomotor is moving |
| `shake <Warhead>` | starts the screen shake that warhead's detonation would |
| `screen` | writes the current screen shake offset |
| `hit <TypeID>:<Warhead>[@<FirerTypeID>] <amount>` | hits every object of that type, whoever owns it, with that warhead, fired by one of the player's objects of another type, or of the named type, and writes each one's strength, berzerk, stun, curtain and disabled-weapons state |
| `action <TypeID> x y` | writes what the player's object of that type, or of a house the map marks `PlayerControl=yes`, would do when clicked on the object standing on that cell |
| `clickon <TypeID> x y [TargetTypeID]` | clicks the player's object of that type, or of a house the map marks `PlayerControl=yes`, on the object standing on that cell, as the player would with it selected. With a `TargetTypeID` it clicks the object of that type nearest to the cell, whoever owns it, so a target that has moved is still found |
| `enter <TypeID> x y [enemy\|ally\|within <cells>]` | sends the player's soldiers or vehicles of that type into the structure or vehicle on that cell, with the order a click gives (a transport starts its radio contact, so a passenger boards it); with `enemy` or `ally`, those of an enemy or an ally of the player instead; with `within`, only those no further from it than that many cells |
| `capture <TypeID> x y [count] [control]` | sends the player's idle objects of that type, or only the first `count` of them, to capture or infiltrate the structure on that cell. With `control`, the objects of a house the map marks `PlayerControl=yes` go too |
| `tabflash` | writes which tabs of the modern sidebar panel flash, one bit per tab |
| `ambient <TypeID>` | writes the ambient sound each object of that type has attached |
| `trails` | writes how many line trails exist and how many of their places still show |
| `ammo <TypeID>` | writes the ammunition and reload countdown of each vehicle or soldier of that type |
| `setammo <TypeID> <count>` | sets the ammunition of the first object of that type the player owns, aircraft and structures included |
| `enable <SuperWeaponTypeID>` | gives the player that super weapon to charge from empty, as a structure does |
| `houses` | writes each house's money, power, spy effects, resource gatherers and powered unit centres |
| `killcounts` | writes, for each house with a kill, the units and buildings it has killed of each other house, by the houses' numbers |
| `houseobjects <house>` | writes the units, infantry, aircraft and buildings the house owns outside limbo, its objects in limbo, the objects it originally owns, and the living vehicles it owns |
| `shortgame <0\|1>` | sets the Short Game option on this copy, as the setup screen does |
| `housenames` | writes the name each house shows to the players |
| `computerai [Classic\|Improved\|Advanced]` | sets how every computer player thinks on this copy, and writes the match's setting and each computer house's |
| `aidefense` | writes, for each computer house, the shares of infantry, armor and air it expects of its enemies, and the base defenses it has planned and built, with those against aircraft |
| `airteams <house>` | that computer house picks no team with a member that does not fly, so its army is aircraft |
| `groundteams <house>` | that computer house picks no team with a member that flies |
| `losslog <0\|1>` | `1` writes `AUTOTEST loss <house> <type> cost <n> at x,y by <house> <type> frame <n>` for each object that is destroyed, with the houses as their numbers. The attacker is the launcher when a spawned craft or missile did it, and `-1 -` without one. `0` stops the lines |
| `matchoptions` | writes the match options the session holds: credits, unit count, tech level, game speed, bases, crates, short game, MCV redeploy, build off ally, allies allowed, superweapons, fog of war, bridge destruction and the engineer option |
| `statics` | writes how many sounds that Play Sound Effect At started are still going |
| `garrisons` | writes every structure that can be garrisoned |
| `radarall <TypeID>` | writes each object of that type whoever owns it, with its owner and whether Is_Radar_Visible plots it |
| `radarblip <TypeID>` | writes each object of that type whoever owns it, with whether Is_Radar_Visible tracks it, whether its radar pixel is shrouded, and which object the radar draws on that pixel |
| `stripfill <column> <count>` | offers building types 0 to count-1 to that sidebar strip and writes how many it took |
| `reaction <TypeID>` | writes each object of the type, whoever owns it, with its mission, the type of its target, and `opportunity 1` when an on-the-move scan chose that target and gamemd would drop it once it is out of reach. A `reaction` line after a `hit` step shows whether the object turned on its attacker |
| `tickedoff <TypeID>` | writes each object of the type, whoever owns it, with `1` when a hit from an enemy has ticked it off and `0` otherwise. A `tickedoff` line after a `hit` step shows whether a hit the object refused still counted as an attack. |
| `radarevents` | writes each radar event in play with its kind number (`RadarEventType`) and cell, then how many there are |
| `radarping <x> <y>` | raises a combat radar event at that cell, as a fight there does, and logs `radarping <x>,<y> raised`, or `suppressed` when an event nearby holds it back |
| `minimap` | writes where the radar draws: `minimap screen <w>x<h>` when it draws at screen resolution on a picture of that size ([INGAME_UI.md](INGAME_UI.md#the-radar-at-screen-resolution)), `minimap sidebar <w>x<h>` with the size of its housing on the sidebar surface otherwise; then the radar picture's rectangle on that surface, its zoom (pixels per half cell across) and the width of its outlines in pixels |
| `radarwell` | writes `radarwell <well> screen <0\|1> wipe <step> label "<text>"`: what the radar well shows (`map`, `none`, `opening`, `closing` or `other` for the player names and movies), whether the radar draws at screen resolution, how far the map has wiped in, from 0 to 16, and the label the build panel shows under the well's mark, empty for none ([INGAME_UI.md](INGAME_UI.md#the-radar-well)) |
| `radarbox` | Writes the radar box on the sidebar surface, where the housing art was last drawn, and whether the art lies inside the box |
| `radaranim <frame> <ticks>` | puts the radar's opening or closing animation at that frame and holds it there for that many system ticks (60 a second), for pictures of a state that lasts a moment; `0` ticks lets it run on |
| `aiscan` | writes each foot object no player owns with its mission, team, target, range and area scan picks, and the nearest player object with whether it is in range and can be fired at |
| `lockscan` | writes each object outside limbo whose IsLocked flag is clear, whoever owns it, with whether its cell is in the local radar now, then the count of such objects and how many of them are in the local radar |
| `gattling <TypeID>` | writes each object of that type, whoever owns it, with its primary facing and the facing it turns to, a building's aim point, the fire error of its primary weapon (a building only), barrel pitch, spin, gattling stage, turret animation frame, target cell, and a building's turret and barrel frame counts |
| `canload <TypeID> x y` | each on-map foot object of that type, of any house, asks the structure on that cell for RADIO_CAN_LOAD and the answer (`static`, `roger`, `negative`) is written, so a script shows what each kind of structure answers to each kind of sender |
| `queued <TypeID>` | writes each object of that type with its cell, mission, whether it is inside a transport, the object it is queued up to enter (`queued-to`, gamemd's QueueUpToEnter) and the object it is in radio contact with |
| `turretcoord <TypeID>` | writes each object of that type, whoever owns it, with its body and turret facings in 256 directions, its TurretOffset, its weapon 0 mounting, and the point Turret_Coord returns relative to its render point, with the body's draw matrix rows |
| `recoil <TypeID>` | writes the recoil phase, frames left and travel of the turret body and barrel of each building of that type |
| `rock <TypeID>` | writes the sideways and forwards tilt of each object of that type, the tilt per frame still to come, its facing and strength, and whether a parasite is inside it |
| `load <TypeID>` | fills the player's objects of that type, a harvester for one, with ore to capacity |
| `partsys` | writes each live particle system with its type, the frames it has left and the object it rides on |
| `bullets` | writes each live projectile with its type, the house whose color scheme it uses and its type's trail delays |
| `bulletpalette` | writes each live projectile with the `CustomPalette` of its image, whether that palette draws it, and its type's `Shadow` flag |
| `bulletrange` | writes each live projectile that has a weapon with its position, the horizontal distance it has flown from where it was fired and its weapon's `ProjectileRange`, in leptons |
| `radbeams` | writes how many radiation beams of each kind are live and how many eruption beams are visible |
| `radlevel x y` | writes the radiation level of a cell on a line of its own |
| `effectheld <TypeID> <AttachEffectType>` | writes whether each live object of that type holds an active effect of that type |
| `effects <TypeID>` | writes the AttachEffect count and multipliers, speed, strength and reload countdown of every live object of that type |
| `price <TypeID>` | writes what the player pays for the type |
| `types <prefix>` | writes every structure type whose ID starts with the prefix |
| `schemes` | writes the color schemes and the scheme each house draws with |
| `textcolor` | writes the colour the player's text is printed in, then the colour his scheme draws objects in under the map's light, then the colour of the money readout |
| `lobbycolors` | writes the number of colors the lobbies offer, then for each its name, swatch and the color scheme (list position and name) a player who picks it is drawn in |
| `seq <TypeID>` | writes an infantry type's art sequences |
| `plan` | writes each computer house's base plan |
| `aisummary` | writes one line per computer house: whether it is defeated, its structures, power and drain, harvesters, other vehicles, soldiers and aircraft (`army`), the objects it has destroyed and lost, the structure it is building and the first base node it has not built |
| `aistyle <house> [Balanced\|Rusher\|Defender\|Raider]` | sets the playing style of an advanced computer player, and writes it. Every copy of a network match has to set the same one in the same frame |
| `aiscore` | writes the frame and a clock in milliseconds, then one line per computer house: its Computer AI, whether it is defeated, its structures, harvesters and army, the objects it has destroyed and lost, and the credits it has spent and holds. The clock differs from run to run |
| `aiunits` | writes the frame, then one line for each vehicle, ship, soldier and aircraft of a computer player that has a destination or a target, and for each harvester: the number of its house, its own number, its type, its cell, its mission, the cells of its destination and target (`-1,-1` without one), the fire error at the target (`-1` without one), whether it moves, and its team |
| `aiorder` | writes one line per computer house on how its army stands: the ground soldiers with a weapon, those on ore, the average number of others within one cell of each times 100, those in a fight more than 20 cells from the base, those of them with at most three others near, its harvesters, the harvesters under way that have not moved since the last `aiorder`, the soldiers that can fire dug in, those of them with an enemy in reach of that weapon, those of these who are dug in, how often its soldiers dug in or packed up since the match began, and the damage its objects took from their own side and from radiation |
| `aiknows [list]` | writes what each computer house with the Advanced Computer AI knows of its enemies: the objects it has a record of, how many are structures, how many it has lost track of, how many no longer stand where it believes, and what they are worth to it. With `list`, one more line for each object. A test game also writes a line `aireason <house> …` for each decision of that Computer AI: the structure it builds and why, the attack plan it prepares, marches or withdraws with, and the odds it saw |
| `startcheck` | logs one `AUTOTEST   startcheck` line per playing house with its waypoint, start cell, land type, whether it holds a construction yard and a refinery and its structure count, then a total line with the houses, yards, refineries, houses on water or rock and houses that sat out for want of room. `tests/autotest/more-players-16.txt` uses it |
| `fps` | writes the game frames counted in the last whole second, which the game's FPS readout shows |
| `uploadverify <0\|1>` | 1 checks each present that the copy kept of every uploaded texture matches the picture it came from; 0 writes the counts of checks and mismatches |
| `stretchprobe` | stretches a block to twice its size for each pairing of ordinary and watched surfaces and writes `ok` or `FAIL` for each |
| `keyrect <x> <y> <w> <h>` | writes how many pixels of the last presented frame inside that screen rectangle hold the map layer key. In a zoomed view on the presenter's map layer, a rectangle clear of the panel and buttons is all key |
| `ally <TypeID> x y` | like `spawn`, but the object belongs to the first house that is an ally of the player. The log says `placed` or `failed`, `no such type`, or `no house allied with the player` |
| `banimstate <TypeID>` | writes each building of that type with its cell, health, building state, animation stage and rate, power and house, then its construction animation, then each animation slot with the animation wanted, the one running, its stage and rate, and whether it is held still |
| `banims` | Logs, for each building animation slot, how many building types use it, how many have a different garrisoned animation and how many have a powered effect. |
| `barrelpitch <dir256> x y` | Sets the barrel pitch of the player's objects on that cell: 64 is level and 0 is straight up. |
| `buildtime <TypeID>` | Logs the build time, in game frames, of the player's first object of that type. |
| `candemolish <TypeID>` | Logs whether each of the player's objects of that type can be sold now, as the sell cursor asks. |
| `owns <House> <TypeID> [count]` | Writes `yes` when the house has at least that many of the type on the map (1 when no count is given), otherwise `no`, counted as `waitowns` counts. The line holds no frame, so a script that waits logs the same line when the game gets there sooner or later |
| `country <Name>` | Logs the country's side, the sides whose list holds it, and the country it is based on. |
| `disguise <TypeID>` | Makes every computer-owned soldier of that type disguise as the player's `AlliedDisguise` soldier. |
| `elevation <TypeID>` | Logs the elevation range bonus each of the player's objects of that type has against each other one. |
| `emp <duration> x y` | Starts an EM pulse of radius 2 and that duration on the cell, from no source. |
| `enterprobe` | Logs each vehicle on the enter mission with the building it heads for, its dock cell and its radio state. |
| `fpscolumn` | Logs the top row and right edge of the superweapon column, the left edges of the messages and the `ShowFPS` counts, and whether the column overlaps either text. A right edge of -1 means the column draws nothing. |
| `fullname <TypeID>` | Logs the name players see for the type and the string label it comes from. |
| `hashparts` | Logs each value the state hash covers, one object per line, so two runs whose hashes differ can be compared line by line. |
| `savefields <Type>` | Logs the rule flags, the emissive and Ivan image keys, the turret bob and palette of unit types and the low power announcement, and for the player's objects of that type the mirage look frame and the recoil. A save and a load in between must leave every line as it was (`save-state-fields.txt`). |
| `heights <TypeID>` | Logs the height above the ground of each object of that type, whoever owns it, with its cell. |
| `highcell` | Logs the highest cell on the map. |
| `ini <section>` | Logs every entry of that section of the rules file, as the game read it. |
| `inrange <TypeID>` | Logs whether each of the player's objects of that type has each other player object in primary weapon range. |
| `interfacescale` | Logs the interface scale the game resolved, the frame it draws in and the zoom the view starts at. |
| `movie <name>` | Plays that movie to its end, with its sound at the Movies option's level. |
| `radarmovie <name> [hold]` | Plays that movie of the `[Movies]` list in the radar, as Play Ingame Movie does. With `hold` the game stands still while it plays, as Play Ingame Movie (pause game) does. In an unattended run a Bink movie in the radar counts game frames in place of the clock, 15 to a second. |
| `msgedge` | Logs the rightmost pixel the message text would reach unclipped, the rightmost pixel a line may reach, and whether the text overruns it. |
| `neutralstrike <TypeID> x y` | Makes the civilian house's objects of that type attack what stands on that cell. |
| `reload` | Reads the rules, art and map overrides again, as the Reload rules command does. |
| `rockerlink <TypeID>` | Logs, for each object of that type, the house and cell of the unit it is `DirectRocker`-linked to (or `-`) and whether its type is `Pushy`. |
| `settilt <TypeID> <degrees> <thousandths>` | Tips each object of that type sideways by that angle with that rocking rate per frame, as a blast that rocked it past the limit would leave it. |
| `saveparts` | Logs whether a save collected in parts on several threads, as replays and the match autosave make it, has the bytes of a save made in one pass. The scenario section, which holds the time of day, is left out. |
| `savetime <count> [path]` | Builds a save that many times (1 to 100) on this frame without storing it as a saved game. It logs the time, size and checksum of each, the time that a save collected in parts keeps the game waiting, and the time and size of each part of the last one. With a path, the content of each goes to `<path>.1`, `<path>.2` and so on; two saves of one frame still differ in the clocks they hold. |
| `sidecounters` | Logs the text and colour each sidebar counter shows, as the last count left them, and the shape frame of each tab's progress bar (-1 for none) while there is one. |
| `statedump <path>` | Writes the game state a save would hold, an index of its records (`<path>.idx`) and the source line that wrote each value (`<path>.trc`), for comparing two runs. The player's view (the map view, the radar, the credit readout) and the scenario's elapsed timer are left out, since they differ between two runs of the same game. |
| `globals <path>` | Writes every variable of the program to the file. `scripts/compare_globals.py <OpenYRGame.exe> <first> <second> [--noise <file>...]` names the variables that differ between two such files, and leaves out the ones that a noise file, from a repeat of the first run, already shows as different |
| `superbar` | Logs whether the superweapon sidebar is on and shown, and the weapons it lists in order. |
| `superbarclick <place> [1]` | Clicks the middle of the cameo at that place through the game window; -1 is the toggle button. A trailing 1 makes it a right click. |
| `superbarfire <place>` | Fires the weapon at that place, as its hotkey does. |
| `uimd <path>` | Reads that file's keys as `UIMD.INI` does, over the values now in force. |
| `unitrecoil <TypeID>` | Logs the recoil phase, the frames left and the travel of the turret body and barrel of each vehicle of that type. |
| `unitstate <TypeID>` | Logs, for each vehicle of that type, its house, cell, mission, team and whether its `DeploysInto` structure fits where it stands. |
| `versus <WarheadID>:<TypeID>` | Logs the warhead's multiplier and targeting switches against that type's armor. |
| `zoomlevel` | Logs the current map view zoom. |
| `poweronline <TypeID>` | writes each building of that type with its cell, mission, building state, whether it is in service (`online`: the test gamemd calls `IsPowerOnline`, false while the structure is built up or sold), whether its gap field runs and whether its sensor array is on |
| `powerreadout <TypeID>` | writes, for each building of that type, the frame, its mission and building state, the output and drain it adds, whether it is in service, and its house's power, drain and whether the house is short of power |
| `bind <Command> <vk> [trigger] [secondary]` | gives the command that virtual-key code (decimal) with the trigger, `0` Press, `1` Double, `2` Hold or `3` Held, which is Press when left out. A conflicting binding is displaced, as the keyboard screen does. The key replaces the command's primary key, or its secondary key with the word `secondary` after a trigger. The log gets the key and the trigger name |
| `blackout <frames>` | starts a spy's power blackout of that many frames on the player's house |
| `bridgeobj <TypeID>` | writes each object of that type on the map, whoever owns it, with its cell, whether it is on a bridge, its height (`z`) and height above the ground (`agl`) in leptons, its layer, whether it is falling, its strength, mission and destination, then how many it listed |
| `bridgeunit <TypeID>` | writes each foot object of that type the player owns with its cell, whether it stands on a bridge, whether its cell is under a bridge or is a bridge deck, and its height |
| `bshadow <TypeID>` | writes each building of that type with the frame its body is drawn from, the frame its shadow is drawn from (half the image's frames further on), that frame's size and how many pixels it sets |
| `bshape <TypeID>` | writes each building of that type with its health, the `ConditionYellow` ratio, building state, mission, shape number, the body frame drawn, the image's frame count and whether its animations are the damaged forms |
| `bunkers` | writes each `Bunker=yes` structure with its cell and the vehicle inside it, or `nothing`; for a bunker that holds a vehicle also the sort value of both, the vehicle's depth adjustment, and the sort value, depth adjustment and YSort of each walls animation |
| `cloudcheck <SoldierTypeID>` | writes whether the type is `NotHuman`, or -1 when no such type exists, how many `InfantryVirus` animations the map holds and how many particles of that animation's particle type are live, so a virus death can be told from an animation to a bare particle |
| `crushcheck <CrusherTypeID> <SoldierTypeID>` | writes, for each vehicle of the first type and each soldier of the second, the soldier's sequence, its dug-in crush protection and whether the vehicle may crush it |
| `cursor <TypeID> x y [hover]` | selects the player's first object of that type alone, hovers it over the object standing on that cell, and writes the action and the mouse shape number it shows. The selection is cleared afterwards. With `hover` the cell is taken as the pointer finds it: the log names `ground` when nothing stands there and `shroud` when the shroud hides the cell |
| `damage <TypeID> <amount>` | hits every living object of that type the player owns for that much unforced damage, and writes its cell, the damage, its strength after and its Iron Curtain timer |
| `damageany <TypeID> <amount>` | like `damage` for the objects of that type on the map whoever owns them, so the trigger events for entering yellow or red health spring as a weapon hit would |
| `defencerange <0\|1>` | Turns the Defense range option off or on, as the options screen does, and writes the setting and the ring of each selected structure |
| `insignia <TypeID>` | Writes the frame of the rank insignia that each object of that type shows, whoever owns it, whether it comes from the stock pips or a file of its own, and the weapon and the number of passengers it goes by |
| `objectpips <TypeID>` | Writes the frame and the place, from the middle of the object, of each pip and of the rank insignia of each object of that type, whoever owns it, then whether it is shown in its disguise, the frame of its blinking and its shimmer |
| `objectdraw <TypeID>` | Writes for each vehicle and aircraft of that type its height and the scale of its shadow, and for a vehicle the type a damaged one is drawn as, its harvesting sparkles, its lean in the air, and the turret of its next shot with how far each turret and barrel has moved back |
| `flyingtexts` | Writes each text that rises over the map, such as an income, and whether the shroud hides it |
| `sidebarcounters <0\|1>` | Turns the Sidebar counters option off or on, as the options screen does, and writes the setting |
| `supercameo <SuperWeaponTypeID>` | Grants the player that super weapon, fully charged, and gives it a sidebar cameo, as a trigger action that grants a special does |
| `cameoplates [0\|1]` | Turns the Cameo label plates option off or on when given a value, as the options screen does, then writes the option and whether the sidebar draws the plates now (a rule or `uimd.ini` key can force them against the option; the classic sidebar never has them) |
| `supportpowerstab <0\|1>` | Turns the Support powers tab option off or on, as the options screen does, and writes the setting |
| `sidebarrows <n>` | Sets the Sidebar rows setting and lays the modern build panel out again at once, as the Graphics page does. Writes the setting and the rows the screen shows |
| `tabfit` | Writes the modern panel's rows, whether its tabs stand in a column or a row, and for each shown tab its rectangle in the panel and whether it lies inside the panel clear of the cameo grid and scroll arrows, then a total of the tabs that do |
| `msgpanel` | Writes the screen column the build panel starts at while it floats over the view, the rightmost pixel the message text would reach unclipped, the message lines, and whether the text runs under the panel |
| `superlabel <place>` | Writes the rectangle of the name the superweapon column prints for the cameo at that place while the pointer is over it, the rows the messages and the ShowFPS counts end at, and whether the name overlaps them |
| `supertab` | Writes whether the support powers tab is wanted and drawn, the tab that lists superweapons, the tab shown, and for each tab the superweapons it lists and how many other cameos it holds |
| `interfacestyle <modern\|classic>` | Switches the in-game interface style in place, as the options do, without a display change |
| `existflags [clear]` | Logs the flags that say an interceptor, a radar jammer or a battery type is in the rules, after clearing them when given `clear`, as in a fresh game that loads a save |
| `evafile <EVA name>` | opens that announcer line's sample for the player's side at no volume, and writes the file and `opened` or `failed`, or `-` when the line has no file |
| `glideclock` | times zoom glides by game frames instead of real time, for recordings |
| `overlaypresent` | marks the UI overlay changed and runs the window message handler, which presents the frame if the refresh interval allows. It is the present a window message makes between draws |
| `helptext <id>` | writes the tooltip text the map gives for the mouse position now, or `(none)` |
| `combatfirst <0\|1>` | Turns the `CombatSelectionFirst` setting off or on for the rest of the run, and writes the setting |
| `holdmove <0\|1>` | Turns `MissileLaunchHoldsMove` off or on for the rest of the run, and writes the setting |
| `hoverat x y` | moves the pointer to the centre of that cell, as `windowmove` does, so the object there is hovered from the next frame, and writes the pointer position |
| `infstate <TypeID>` | writes each soldier of that type with its cell, sequence, stage, shape, facing, whether it is prone, mission, height, fear, whether its type turns as a jump jet, and the direction to its target or -1 |
| `ironcurtain <TypeID> <frames>` | puts each object of that type, whoever owns it, under an Iron Curtain for that many frames, and writes its cell |
| `lansession` | marks the game as a network game, so the steps can see the multiplayer limits |
| `laserpin <tick> <brightness>` | draws every airstrike laser line with that wall-clock tick (milliseconds divided by 128, which sets where the line's structure end jitters to) and that brightness (190 to 255 is red at that level, 256 to 270 is orange) instead of the live ones, so a `windowred` count of the line repeats from run to run. A negative tick goes back to the live values. It logs `AUTOTEST laserpin tick T brightness B` and does not change the game |
| `lift <TypeID>` | writes each object of that type with its cell, height above the ground, locomotor, jump jet state, the state of its magnetron hold (attacked, let go, crashing) with the types of the object holding it and the object it holds, then its strength, limbo state, weight, layer, Iron Curtain, sinking state, facing, bridge state, height and sequence |
| `layercheck` | with `GpuTerrain=yes`, compares the tile layer the GPU keeps with the software's when the next map pass goes to the GPU, and writes `GPU_LAYER frame N: WxH, colour differing A, depth differing B`, with the rectangle that holds the differing pixels (`within WxH at x,y`) and the first one with its values, the GPU's first, when any differs. WxH is the part of the layer that holds a drawn picture, which is less than the view just after a zoom step. A line without a difference also counts the translucent blits since the last one, and those that read the colour under them back. `GPU_LAYER frame N: not compared, <reason>` means the GPU held no whole layer ([GPU_DRAW_ALL.md](GPU_DRAW_ALL.md#stage-1-on-this-base)). The software's layer is redrawn whole first when it misses draws, and a whole redraw can differ from the draws it replaces; run `layerkeep 1` first to compare every draw |
| `layerdrop` | with `GpuTerrain=yes`, ends the record of the tile layer the GPU keeps, so that the map passes read the software's layer from uploads until the next whole redraw, which follows at once when that layer misses draws |
| `layerpaint` | fills the software's tile layer in the map view with magenta (0xF81F), so that `layerpainted` finds what the next draws leave undrawn. With `GpuTerrain=yes`, run `layerkeep 1` first |
| `layerpainted <name>` | writes `AUTOTEST layerpainted <name> moved X,Y new pixels N undrawn M`: how far the drawn view moved since `layerpaint`, how many pixels of the view came in since then, and how many of those no draw covered, with the rectangle that holds them (`within WxH at x,y`) and the first one when there are any. The part of the view that was there before keeps the paint and is not looked at |
| `layerkeep <0\|1>` | with `GpuTerrain=yes`, `1` makes the software draw its tile layer beside the GPU's, as it did before it left it undrawn; `0` goes back |
| `gpumemory <label>` | writes `AUTOTEST gpumemory <label>: N textures A MB, render targets B MB, GPU in use C MB; made so far M textures, D MB`: what bgfx holds, the GPU memory the process uses, and how many textures the map passes and the presenter have made since the game started. The memory figures depend on the machine and the other programs using the GPU |
| `devicelost [refusals]` | Makes the next present report a lost graphics device, as a Direct3D 11 present that returns `DXGI_ERROR_DEVICE_REMOVED` does, so the renderer is released and started again ([DEVICE_LOSS.md](DEVICE_LOSS.md)); the next `refusals` restarts fail, as while the display is unavailable. Also a menu step (`ui devicelost`) that runs while a movie plays |
| `failload` | Menu step. The next save load fails once its pointers are resolved, after it has taken the running game down, as a save with an orphan pointer does (`tests/campaign/save-load-menu-failed-battle.txt`) |
| `ui failsave <file>` | Menu step only. Every save of that file of the user folder fails, as on a full disk, until the step names the file again: a folder with the name of the temporary file stands in its way (`tests/autotest/settings-save-failed.txt`) |
| `closewindow` | Closes the game's window, as its close button and Alt+F4 do. It is a menu step and, with a frame number, a game step (`tests/autotest/close-window-menu.txt`, `close-window-match.txt`) |
| `devicestate` | Logs `AUTOTEST devicestate lost <0\|1> restarts <n> renderer <name>`: whether the renderer is waiting for a restart, how many restarts have succeeded since the game started, and the graphics API running (`none` while waiting). Also a menu step (`ui devicestate`) that runs while a movie plays |
| `minimised <0\|1>` | While 1, presents are skipped as for a minimised window; the hidden window itself is left alone. Also a menu step (`ui minimised`) |
| `ui focus <0\|1>` | Menu step only. Counts the game window as out of focus (0) or in it (1), which an unattended run never is otherwise. It runs while a movie plays, so a test can see whether the movie pauses (`BINK <name>: paused out of focus`). See `tests/autotest/bink-movie-focus.txt` |
| `texturecheck start`, `texturecheck <most> <label>` | The first remembers how many textures the map passes and the presenter have made. The second logs `AUTOTEST texturecheck <label> ok` when they made at most `<most>` since, and otherwise how many they made |
| `mapbuffers` | writes `mapbuffers zoom steps N, A of them made buffers, B buffers made`: the zoom changes since the game started, how many of them made a map surface or a depth or alpha buffer, and how many they made in all ([PERFORMANCE.md](PERFORMANCE.md#zoom-changes)) |
| `spareplanes` | at a zoom of 1, writes `spareplanes <surface> <mask> WxH, N bytes not zero` (or `unbound`) for the emissive masks of the spare map composite and tile surfaces. They must be bound and zero, so the first zoom out allocates and clears none ([PERFORMANCE.md](PERFORMANCE.md#drawing-the-new-edges)) |
| `mapclick x y` | a left click at that screen point, given straight to the map as the window gives it |
| `padstate <TypeID>` | writes each building of that type, whoever owns it, with its owner, cell, link count and the type of the object in each radio slot, `-` for an empty slot |
| `pips <TypeID> x y` | writes the inputs of the occupant pip gate for the building of that type on that cell: owner, passive, allied, pips for all, can be occupied, shows pips, maximum and current occupants, hover, selection, whether the pips are visible to the player, and whether occupant pips are drawn. A cell with another building or none gives `no such building` |
| `pitch <dir256> x y` | sets the barrel pitch of the player's objects on that cell to that direction in 256 steps, 64 level and 0 straight up, and writes each |
| `planes` | writes each aircraft on the map with its cell, mission and passenger count |
| `playanim <AnimTypeID> x y [house]` | plays one loop of that animation over the cell, owned by the house when one is named |
| `forgetarmors` | drops the armor types and the `[MouseCursors]` entries the rules declare, as in a game that has just been started, and logs how many armor types are left; a saved game loaded afterwards has to bring them back |
| `oldsave <file>` | rewrites a saved game, such as `QUICKSAVE.SAV`, without the listing fields added after Beta 37, so a test can load a save as an earlier build wrote it |
| `longsave <length>` | copies the quick save to a file whose name has that many characters, lists the saves as the load window does and logs whether the main menu finds a save, then deletes the copy |
| `orphanload [again\|end\|drawers]` | loads the quick save, then loads it once more with one pointer that nothing answers, and logs for each load whether it succeeded and whether the game is left unplayable. `again` loads the save a third time and `end` deletes what the failed load left. `drawers` counts the animation drawers the failed load left noted, which must be none. The run ends there |
| `usersettings <directory>` | makes that directory the player's own, saves the settings with another scroll rate, and logs whether the file landed there and reads back, and whether the working folder's copy was left alone. It also logs the game speed it saved and the one being played. Everything is put back afterwards |
| `campaign [turn]` | writes the campaign of the running mission by the name a save records, the scenario's file and whether its number is in the campaign list. `turn` first moves the list's first campaign to its end, so the others get new numbers, as when a mission pack is turned on or off; the mission keeps its campaign, and a load reads the list again in its own order |
| `hostmap <file>` | judges copies of a listed map as a LAN guest judges the one the host sends, and writes whether each is taken: the map itself, one a byte longer, and one of the same length with another digest. For a map without a digest the last one differs in its first letter, and a guest takes it, since nothing tells the two apart (`tests/autotest/lan-host-map-check.txt`) |
| `receivemap <file> [own]` | stores a small file under that map's name as a finished download from a LAN host does. Writes whether the name then finds the host's file, whether the player's own folder is as it was, whether a guest finds the received map again, and whether the name finds the player's map again once another map is chosen. With `own`, the player's folder gets a file of that name first and loses it at the end |
| `smudgeline <value>` | reads a `[Smudge]` line with that value, such as `CR1,60,60,0`, as a map's is read |
| `matchsave` | asks every machine of a network match to save it on the same frame, as Save in the game menu does |
| `matchload [place]` | on the host, asks every machine to load a save of the network match, as a pick in the load list does. The saves offered count from the newest, which is 0 and the default. The log says how many are offered and whether the load was asked for. `matchload wait` is the line for the other copies. The lines after either one run in the loaded game, so a line written before and after it runs in both |
| `timedsave` | asks for a timed save on the next frame, as when the interval runs out |
| `loadfile <file>` | loads that file of the `Saved Games` folder and writes whether it loaded and whether the scenario's input is locked. The game does not run the rest of that frame, so what follows is not the same as in the game that was saved; use `command QuickLoad` to compare the two |
| `savetrip <name> <frame> <frames> [dump frame]`<br>`savetrip <name> resume [dump frame]`<br>`savetrip quit` | Shows whether a load changes the game. The game is saved on `<frame>`, or on the first later frame on which a player could save, plays `<frames>` frames, loads the save, takes the script back to where it stood and plays the same frames again. The log says whether every frame had the same state hash. The state a save would hold is also compared on the first frame, the last frame and `[dump frame]`. If it differs, the log names a file that lists the class and the source line of each differing value. When `syncrec on` came first, the recorded draws are written beside each dump (`.rec`). With `resume` a second run, whose script has the same lines apart from this one, plays on from the files the first run left in `Saved Games`. `quit` ends the run after the last trip. The first pass writes the steps' own log lines too, so each appears twice. `tests/autotest/save-emp-and-supers.txt` |
| `missionsave [load]` | writes the file and name of the save that the lost mission window offers for the mission being played, or `none`; with `load` it loads that save and writes the frame the game goes on from. `tests/autotest/objective-saves-sov01.txt` |
| `refusedload` | loads a damaged copy of the quick save through the load dialog's code and writes whether it was refused and whether the scenario and the map are still active, so the running game takes input |
| `alphashapes` | Logs `AUTOTEST alphashapes <n>`: the number of light shapes. An animation whose type has an alpha image owns one, and it must be gone once the animation is (`tests/autotest/alpha-shape-anim-gone.txt`) |
| `leftovers` | Logs `AUTOTEST leftovers feet <n> of <m> units, soldiers and aircraft, voxel anims <v>, ion blasts <b>, waypoint held <0\|1>, button held <0\|1>`. The two counts of units differ when a list still holds objects of a game that is over. Also a menu step (`ui leftovers`) |
| `raise x y width height level [slope]` | sets the ground height of that block of cells to the level, so a test can put a cliff under a building. A fifth number sets the slope shape of the cells too, where it is left alone otherwise. Cells off the map are skipped, and the rest are not redrawn or re-zoned |
| `landscan x y width height` | writes one `landscan` line per row of that block, two characters per cell: the land type as a digit (0 clear, 2 water, 3 rock, 5 ore, 6 beach, 7 rough) and the height level as a letter from `a` for 0, or `##` for a cell with a structure or a terrain object. A script uses it to find open ground to build a test on |
| `shotlog <0\|1>` | `1` writes a `SHOTTRACE` line for each projectile that bursts: the frame, weapon, projectile, firer, the cell it was fired from, the target and its cell, `hit` when the target lost strength or was destroyed (`miss` otherwise, `ground` for a cell target), the blast's offset from the target's center in leptons and in cells, the blast's height above the ground and the target's. `scripts/shot_accuracy.py` turns the lines of `tests/autotest/shot-accuracy.txt` into a hit-rate table. `0` stops the lines |
| `cellattack x y tx ty` | the object on cell x,y, whoever owns it, attacks what stands on cell tx,ty, on the ground or else on a bridge deck, so a test with several objects of one type can give each its own target |
| `repairmission <TypeID>` | puts the player's foot objects of that type on the repair mission, so the depot search of `UnitClass::Do_MISSION_REPAIR` runs |
| `harvestmission <TypeID>` | puts the player's foot objects of that type on the Harvest mission, as a harvester placed by a map starts, so a script can hand a mining harvester to another house |
| `scriptedzoom <0\|1>` | Turns the scripted scene zoom option off or on, and writes the setting |
| `reducemotion <0\|1>` | Turns the Reduce motion option off or on, and writes the setting |
| `sceneheight <map pixels>` | sets the rules' `ScriptedCameraHeight`, the height of map a scripted scene shows, for the rest of the run |
| `scriptzoom` | writes the game frame, the zoom drawn and the zoom shown, the map pixels the view shows, its centre, whether a scene that took the input still holds the zoom, and the input lock |
| `cinematic` | writes the frame, whether a cinematic (an epilogue map played from the Movies menu) is active, whether the sidebar is up, whether the input is locked and the pointer hidden, and the scenario name; the cinematic's end logs `AUTOTEST cinematic ended frame <n>`. `tests/autotest/epilogue-cinematic.txt` |
| `selected` | writes how many objects are selected and their types |
| `sensors` | writes each vehicle, soldier or aircraft with `SensorsSight` coverage, with its cell, the cell and radius it last laid coverage for, and whether its own cell counts as sensed for its owner, then the number laying coverage and the cells sensed for the player |
| `shape [rate]` | writes the mouse shape the map shows now (`MouseType` number, 21 is can-attack), the first frame of its cursor entry, the frames the loaded cursor sheet holds, and the shape on screen, which an override such as the panel's normal pointer can change. With `rate` it also writes the time between two frames of that cursor, 0 for a still one |
| `shapechanges` | logs `shapechanges <count>`: how many times the pointer's shape or size changed since the last `shapechanges` step; a pointer resting in one place should give 0 or 1 |
| `spawns <TypeID>` | writes each object of that type with its owner, cell, body and desired facing in 256 steps, whether it is rotating or moving, its locomotor destination, its target and mission. An object with a spawn manager also gets a `spawncycle` line with the current and queued targets, cycle status, next spawn frame and the status of each spawn |
| `swaim <SuperSection> x y` | aims that super weapon as its cameo click does, then writes whether the cell is under shroud, the object under it, the action they give, the mouse shape that action shows, and the weapon's range and line multiplier. A name that is no super weapon gives `no such super weapon` |
| `teams` | writes each team with its house, member count, current script mission, flags and script line. A team below full strength also gets lines with the members it lacks and why, and its recruiting values |
| `teamtrace <0\|1>` | `1` writes a `TEAMTRACE` line for each team script line a team starts, for each AI trigger a computer house picks (`trigger <name> chosen from <n>, teams <first> <second>`, where n counts the triggers that passed) and for each superweapon a house fires (`super <type> fired at cell x,y`). `0` stops them |
| `detaillog <0\|1> [lines]` | `0` stops the `AUTOTEST` lines that game code writes on its own, such as blasts, hits, shots, detonations and animation damage; `1` starts them again with a budget of `lines` lines (150,000 when omitted). A run also starts with a budget of 150,000; when it is spent the log says `AUTOTEST detail lines stop at frame N after M lines` and no more of these lines are written until the next `detaillog 1`. Lines from script steps and `DAMAGETRACE` lines are still written. The budget keeps a long mission under the 64 MB log size limit |
| `damagetrace <TypeID\|*\|->` | writes a `DAMAGETRACE` line for each hit an object of that type (`*` for every type) takes or deals, whoever owns it: the frame, its cell, the attacker's type and house (`-` for none), the warhead, the damage before armour (`raw`), the blast distance, the armour, the warhead's Verses against it, the owner's country armour multiplier, the number of attached effects and their armour multiplier, the damage after armour and Verses, the strength before and after, and `refused` when a rule turned the hit away before armour was applied. A vehicle that crushes an object of that type writes `crushed by <type> of <house>` (a crush takes no damage, so it also passes DebugInvulnerable). `-` stops the lines |
| `animtrace <0\|1>` | writes a line for each animation that is made: the frame, its type, position and delay |
| `fieldclear x y radius` | takes every object within that many cells of the cell off the map without killing it, and every projectile |
| `fielddisarm x y radius` | keeps the objects there that are not the player's from firing, so a target stands still under fire |
| `fieldstrike x y radius <TypeID> [friend]` | the player's objects there attack the nearest enemy object of the type there, or with `friend` the nearest one of the player or an ally. The order goes through the event queue, as a click does. Writes what a click would do, the weapon each picks and its `Can_Fire` answer |
| `fieldstate x y radius` | writes one line for each object there with its place, strength, mission, target, rank, ammo, weapon and every state a weapon or an ability can change (EMP, berserk, Iron Curtain, mind control, bombs, attached effects and their multipliers) |
| `threatscan <TypeID> <ThreatType flags>` | writes the target that the first object of that type, owned by a house that is no ally of the player, picks anywhere on the map for those flags, or `-` for none |
| `weaponkeys [Name]` | writes `weaponkeys <Weapon> distributed <0\|1>` for the weapon with that name, or every weapon: whether it read `DistributedWeaponFire=yes` |
| `weaponinfo <TypeID\|Weapon> [armor ...]` | writes the values in effect after the rules files and the map are read. For an object type: its strength, armor, speed (0-255), ammunition and reload, then one line for each of its primary, secondary, elite primary and elite secondary weapons (`none` for an empty slot). For a weapon name: that weapon's line. A weapon line gives its damage, ROF, range and minimum range in leptons, burst, speed, laser and rad-beam flags, projectile with ROT, acceleration and invisibility, and warhead with CellSpread, PercentAtMax, Conventional and its multiplier against each armor named after the type |
| `typedump [Name]` | writes the main fields of every weapon, projectile and warhead type, or only those with that name, one line each |
| `water x y` | writes the open water cell nearest to that cell |
| `wheel <step> [x y]` | glides the zoom by that step around a screen point, as the mouse wheel does, so it stops at the same zoom-out limit as `zoom`. Without a point the zoom centres on the middle of the map view |
| `windowdark <name> <x> <y> <w> <h>` | logs `AUTOTEST windowdark <name> x,y WxH mean M darkest D`: the mean and the darkest value of the red, green and blue average (0 to 255) over that window rectangle, counted from the top left, as `windowshot` would show it. The step holds the script until the line is logged (see below) |
| `windowred <name> <x> <y> <w> <h> [first]` | logs `AUTOTEST windowred <name> x,y WxH red R green G blue B reddish N`: the mean of each colour (0 to 255) over that window rectangle, counted from the top left, and the number of its pixels whose red is 192 or more and exceeds both green and blue by 64 or more. Unlike `windowdark`, the view is not redrawn whole before the capture, so the line counts what the player sees, including parts of the cached map layer that no redraw has refreshed. With `first` it measures the first picture presented after the step, which shows a fault that lasts one present. The step holds the script until the line is logged (see below) |
| `windowshot <name> [asis]` | saves what the window shows, map layer included, as `<name>.tga` in the screenshots folder. The view is drawn afresh first; with `asis` it is shown as the last frames left it, so a part of the tile layer that should have been redrawn and was not shows in the picture, and a deferred light fade ([GPU_MAP.md](GPU_MAP.md#light-fades)) shows its scaled picture. The step holds the script until the file is written (see below) |
| `blendshot <name> <fraction>` | a `windowshot` drawn at that fraction of the way from the previous game frame to the current one (0 to 1), as the draws between game frames are. It needs a render frame rate above 0 (`-RenderFrameRate` of `run_autotest.ps1`), which makes the moving units remember where they stood |
| `blendprobe <TypeID> <fraction>` | logs `AUTOTEST   blendprobe <type> shift X,Y`, the pixels a unit of the type is drawn from its current place at that fraction, and for each animation attached to it a `blendprobe anim <type> shift X,Y same 1` line, which is 1 when the animation shifts as far as the unit |
| `drawnpath <TypeID\|all\|end>` | follows where the units of the type, or every unit, are drawn and which way they face, over every map draw, and at `end` logs `AUTOTEST drawnpath <type> draws N moves M backward B furthest F turns T turned back K`: the draws, the times a unit's drawn place changed, the times it went back against the unit's way by 2 pixels or more, the longest such step in map pixels, the times a body or turret was drawn turned further, and the times it turned back against its turn. It needs a render frame rate above 0 |
| `windowcompare <name> [x y w h]` | captures the window as the last frames left it, then drawn afresh, and logs `AUTOTEST windowcompare <name> WxH differing N stale columns C stale rows R`: the pixels that differ (inside the window rectangle when given), and the pixel columns and rows with 48 or more differing pixels, which a strip the scroll left stale produces and an animation does not. A second line gives the rectangle the differences cover. The captures are `<name>-asis.tga` and `<name>-fresh.tga`. Like `windowshot`, it holds the script until both are written |
| `rightdrag <dx> <dy> <ramp> [hold]` | presses the right button in the middle of the map view, moves the pointer toward that offset in equal steps over `ramp` game frames (one move a frame), keeps it there for `hold` frames and releases, as a player's drag scroll does. The map scrolls through the coast scroll; the offset sets the speed (14 pixels is slow, 300 fast), and the scroll follows the wall clock as real scrolling does. It logs `AUTOTEST   rightdrag start ...` and `rightdrag released view x,y`. See `tests/autotest/rightdrag-scroll-shroud.txt` |
| `xbutton <1\|2>` | A press and release of side button 1 or 2 at the pointer, given to the window as the mouse gives it |
| `carriedover` | Logs what an earlier game or a lobby of the same run could leave behind: the structures whose place on the radar does not fit its picture, the frames for which order lines still show, the theater animations whose loop end is not measured, whether the chronoshift screen effect runs, the superweapon, build off ally and bases options, and the game speed |
| `viewstate` | Logs `AUTOTEST viewstate battle <0\|1> held <0\|1> zoom <z> display <z> view <w>x<h> screen <w>x<h> speed <n> session <n> player speed <n> battle rate <fps> fps`: whether a menu battle runs, whether it holds the player's zoom aside, the map view zoom (as `zoom` gives it) and the zoomed and on-screen view sizes, the game speed and session game speed the battle runs with (-1 with no battle), the game speed option, and the battle's frame rate. The menu script's `ui battleview` step logs the same line. See `tests/autotest/menu-battle-zoom-skirmish.txt` |
| `shellmaps` | Logs one `AUTOTEST shellmap <file> <accepted\|rejected> theater <t> starts <n> modes [<list>] visible <w>x<h> gap <min> to <max>` line for each listed map, with a `reason` line for a rejected one, then the counts: whether the menu battle's automatic pick takes the map. The gaps are the shortest and longest distance between two start positions in map pixels. See `tests/autotest/menu-battle-maps.txt` |
| `zoom <factor>` | sets the map view zoom at once, measured from the screen's own pixels (0.5 shows twice as much), and writes the view and screen sizes. It is held to the player's zoom-out limit, so a script that zooms out further needs `DebugMode=yes` in its `-Settings` (`[Options]`) |

Some steps count the objects of a house the map marks `PlayerControl=yes` as the player's, and others do not. `select`, `selectadd`, `waitcell`, `strike`, `strikeobj` with an attacker type, `spy` and `teamspy` count those houses' objects as the player's. `move` and `attack` select them too, but they order only the player's own objects (`Is_Player_Object`), in local and network runs alike. `order`, `planmove` and `planguard` order only the player's own objects; `forceattack`, `capture` and `groupmove` do the same unless given `control`.

`windowdark`, `windowred` and `windowshot` hold the script until their capture is written. The step ends its game frame's steps. The main loop then runs no game frame: it draws the view as that frame left it (at full blend, whatever `RenderFrameRate` is, and redrawn whole except for `windowred`), asks for the capture, and presents until the capture is logged or saved. The picture is of the game frame the step ran on, so the result does not depend on how many frames the renderer takes to deliver it, on the game speed or on `-Uncapped`. Steps authored on the same frame after the capture step run on the next game frame, and the capture steps after it wait their turn. If a capture has not arrived after 10 seconds the log gets `AUTOTEST windowdark <name> FAILED no capture in 10000 ms` (`windowshot` for a shot) and the script goes on; with no renderer running it gets `FAILED no renderer`. A script that measures an object must leave the object time to stop first: `windowdark` reports the picture at that frame, moving or not.

Every step writes an `AUTOTEST` line to the debug log. A flak shot writes `AUTOTEST scatter fire` (an arcing shell that is not invisible) or `AUTOTEST scatter moveto` (an invisible shell), with the range, distance, spread, angle draw and the aim point before and after the scatter, in leptons. The shell's burst writes `AUTOTEST flak impact`, at the cell where it detonates. A nuclear missile writes `AUTOTEST missile leaves` with the frame its silo launches it, `AUTOTEST nuke payload released` where its carrier bursts, `AUTOTEST nuke blast builds up` where the payload lands and `AUTOTEST nuke detonates` with the frame and coordinates of the blast. `ScreenCapture` and `record` save pictures to A shot's flash writes `AUTOTEST muzzle frame`, with the firer, weapon, anim, the size of the weapon's `Anim` list, the turret facing and the start point. A bolt or radiation beam writes `AUTOTEST beam end`, the point it ends on and the target's center. A bullet's blast writes `AUTOTEST explode frame`, with the warhead, the land type, the damage and the animation picked. A wave made for a sonic or magnetron weapon writes `AUTOTEST wave`, with its type number, the points it runs between and whether it is aimed at an object or a cell. A laser shot writes `AUTOTEST laser zap`, with the firer, the weapon that fired, the weapon the beam takes its look from and the beam's duration; the beam itself writes `AUTOTEST laser beam`.
the `Screenshots` folder of the user data directory, numbered in order, so a recording can be joined
into a video with `ffmpeg -framerate 30 -i SCRN%04d.png out.mp4`.

```text
30 command CenterBase
40 select AMCV
45 command DeployObject
310 produce GAPOWR
1500 place GAPOWR
2000 dump
2000 command ScreenCapture
2100 quit
```

To add a command, write a `static void <Name>_Step(StepType const & step)` in `code/autotest.cpp`,
add the command's name and that function to the handler table in `Run`, and add its row to the
table above. A command missing from the handler table writes `unknown command` to the log.

The menu script step `ui hudrows` logs `AUTOTEST hud rows <rows> saved <setting>`. The first value is the sidebar
rows the build panel uses at that moment, including a preview still open. The second is the `SidebarRows` setting.
Use it to check a settings screen after a `ui choose`, `ui click` or cancel.

The `hudtexts` command, or the menu script step `ui hudtexts`, logs each text of the HUD documents on show as `AUTOTEST hud text "<text>" at <x>,<y> size <w>x<h> color #<rrggbb> font <px>`, with the content box in window pixels (where the glyphs start, not the plate's padding) and the glyph height (the font size), then `AUTOTEST hud documents <n> texts <n>`. A document whose opacity is below 1 also logs `AUTOTEST hud document opacity <value>`, and a hidden one is left out. With `HudFramework=no` it logs no document.

The menu script step `ui key <name>` presses and releases a key in the menus: `escape`, `return`, `tab`, `space`, the arrows (`up`, `down`, `left`, `right`), `pageup`, `pagedown`, `shift`, `ctrl`, `alt`, `plus`, `minus`, a letter or a digit, after any of the prefixes `ctrl+`, `shift+` and `alt+`, such as `shift+right`. The key goes to the element that has the keyboard.

`ui drop <path>` drops a file or folder, below the script's folder, on the window. The mission list and the Mods page install it. `ui modsmake clean` deletes the mission pack it installed.

The menu script step `ui hudlayout` logs the HUD layout as the `hudlayout` command does, so a settings screen can be checked
while it is open. `ui drag <id> <dx> <dy> [<fx> <fy>]` presses the mouse at a point of the element, the centre unless
fractions of its box are given, moves it by that many window pixels in four steps and releases it. `ui settingsfile <Section>
<Key>` logs `AUTOTEST settingsfile <Section> <Key> <value>` for what the settings file holds on disk, or `(none)`.
The menu script step `ui problems` logs `AUTOTEST ui problems <count>`, the number of warnings and errors RmlUi has reported since the game started. `tests/autotest/mission-browser-rows.txt` uses it to check that opening and closing a mission group reports none.

The menu script step `ui value <id>` logs `AUTOTEST value <id> <value>` for a drop-down or other form control: for a drop-down, the value of the chosen item. `ui setting <Key> [<Key> ...]` logs `AUTOTEST setting <Key>=<value> ...` in one line, the value each named client setting of `code/optionsettings.cpp` holds now (a switch is 0 or 1, a named setting its number, and an unknown key `?`). `ui set <id> <value>` on a drop-down picks the item with that value as a click on it would, which `ui choose` does not do reliably for every drop-down. `tests/autotest/graphics-presets-page.txt` uses these three steps to walk the Graphics quality presets and log the switches each one sets, and `tests/autotest/graphics-presets-shots.txt` takes shots of the page for each preset with Advanced closed and open.

The menu script steps `ui hover <id>` and `ui focus <id>` move the pointer to the middle of an element and give it the keyboard focus, as a player would, so a tip line can be checked. `ui hover <id> <fx> <fy>` moves the pointer to a fraction of the element's box, which may lie outside it: `ui hover lobby-mode 0.3 -4` points at an item of the drop-down list opened above the box. `ui attr <selector> <attribute>` logs `AUTOTEST attr <selector> <attribute> <value>` (or `(none)`), `ui style <selector> <property>` logs `AUTOTEST style <selector> <property> <value>`, the value the style sheets give the element in its state now (or `(none)`), and `ui count <selector>` logs `AUTOTEST count <selector> <n>`, counting only elements that are shown. `ui cue join|leave|message|start` plays a lobby cue and logs `AUTOTEST lobby cue <name> played` or `muted`. `tests/autotest/lobby-tipbar-*.txt`, `lobby-locked-look.txt`, `lobby-start-pins*.txt`, `lobby-sounds.txt` and the manual `cncnet-game-glyphs.txt` use them; the cue logic itself is checked by the `lobbycues` unit test.

The menu script steps `ui played <map file>`, `ui won <map file> [level]` (the level is 0 Easy, 1 Normal or 2 Hard) and `ui forget` set up what the map picker's Recent list and the mission list's progress show: they note a game on the map, record a won mission and clear the won missions, as a game would. `ui stat <skirmish|network|campaign> <won|lost|left> <country> <map> <score or -> <seconds>` adds a match to the statistics and `ui forgetstats` resets them, for `tests/autotest/stats-page.txt`; an underscore in the map stands for a space. A real match in an autotest run counts in the statistics only with `[Statistics] InTests=yes` in the run's settings (`stats-skirmish-win.txt`, `stats-skirmish-loss.txt`, `stats-autotest-not-counted.txt`, `tests/campaign/stats-restart-left.txt`); the run's own user folder holds the file, never the player's. `tests/autotest/mission-won-difficulty*.txt` check the "Won on Hard" text of the mission list. `tests/autotest/lobby-room-pins*.txt` check the start pins of the LAN and CnCNet rooms (the CnCNet one is manual and needs the stand-in).

The menu script step `ui text <selector>` logs `AUTOTEST text <selector> <text>`, the text of the first element a CSS selector finds on a visible screen (`#swatch0 .colour-name`, `#seats .seat:nth-child(2) .col-color`), so a script can check that two parts of a screen say the same thing. `tests/autotest/cncnet-own-colour.txt` joins the stand-in's room as a guest and logs our own colour in the player row and on the colour button, which must agree; start the stand-in with `--guest-colour=-1` to seat the guest with Random as its colour, so the button must say Random too. `tests/autotest/skirmish-lobby-fit.txt` fills the modern skirmish lobby up to eight seats and logs whether the switches frame lies inside the panel's content box at each step (`ui inside switches content`), with the panel's own padding left below it.

The menu script step `ui samefont <selector> | <selector>` logs `AUTOTEST samefont <selector> <size>dp | <selector> <size>dp: 1` when the first element each selector finds on a visible screen has the same font size, otherwise `: 0`. `tests/autotest/skirmish-colour-font-classic.txt`, `skirmish-colour-font-modern.txt` and the `lan-room-columns-*.txt` scripts use it to keep the colour button's text the size of the drop-downs beside it. `ui gap <id> <id> <minimum>` logs `AUTOTEST gap <id> <id> <gap>dp (min <minimum>dp): 1` when the vertical gap in dp from the bottom of the first element to the top of the second is at least the minimum; `tests/autotest/lan-room-spacing-720.txt`, `-1080.txt` and `-2160.txt` keep Start 20dp below the last switch row of the modern room at those window sizes, and `cncnet-room-spacing-1080.txt` (needs the stand-in) does the same for the CnCNet room.

The menu script step `ui disabled <id>` logs `AUTOTEST disabled <id> 1` when the element has the `disabled` class or attribute, otherwise 0. `ui shown <id>` logs `AUTOTEST shown <id> 1` when the element and its ancestors are displayed, and 0 when a `data-if` or a style hides it; `tests/autotest/mission-browser-ids.txt` uses it to check that the map file name shows only in debug mode. `ui wkey <name>` presses and releases a key through the shell's window events, as a player's keyboard does, where `ui key` hands the key to the document directly.

The menu script step `ui preview <name>` opens a dialog that no menu path reaches, with sample data: `message`, `confirm`, `version`, `abort`, `desync`, `desync-wait`, `reconnect` or `reconnect-hide`. It exists to test their layout; `tests/autotest/ui-dialog-samples.txt` checks the buttons of each lie inside the panel and are of one size, and `tests/autotest/lan-room-rows-modern.txt` checks the LAN room's rows and buttons.

The menu script step `ui audit <name>` logs `AUTOTEST audit screen <name> <document> dp <ratio>`, then one `AUTOTEST audit` line for each button, heading, label, field, slider, scroll bar, panel and row of the visible screens: its tag, id and classes, font size, position, size and padding in dp, text and background colour, corner radius, weight and text. `tests/autotest/ui-tour-main.txt`, `ui-tour-play.txt`, `ui-tour-dialogs.txt` and `ui-tour-classic.txt` take a shot and an audit of each screen; [UI_CONSISTENCY.md](UI_CONSISTENCY.md) names the values the audit is read against. `ui overflow <name>` logs `AUTOTEST overflow <name> <tag>#<id> box <w>x<h> over <x>,<y> "<text>"` for each visible element with text of its own whose content reaches outside its box (by `x` dp across or `y` dp down), then `AUTOTEST overflow total <name> <count>`; scroll bars, sliders, drop-downs and boxes that scroll or clip are skipped. The modern `ui-tour-main.txt`, `ui-tour-play.txt` and `ui-tour-dialogs.txt` call it after each audit. `ui samesize <id> <id>` logs `AUTOTEST samesize <id> <w>x<h>dp | <id> <w>x<h>dp: 1` when the two elements have the same size to within half a dp, otherwise `: 0`. `ui centred <id> <id>` logs `AUTOTEST centred <id> <id> off <dp> width <percent>%`: how far the first element's horizontal centre lies from the second's, and the first's width as a share of the second's. `ui order <id> <id>` logs `AUTOTEST order <id> <id> left: 1` when the first element ends left of the second and on the same row. `tests/autotest/ui-consistency-modern.txt` and `ui-consistency-classic.txt` use them to keep the dismiss button left of the confirm button, both of one size, on the lobbies, the mission browser, the colour picker, the options pages and the Mods page of the modern style, and OK before Cancel in the classic one.

The menu script step `ui checked <id>` logs `AUTOTEST checked <id> 1` or `0`, for whether the element has its `checked`
attribute. A check box has it while ticked.

The menu script step `ui overflow <name>` logs an `AUTOTEST overflow` line for each text on the visible screens that reaches outside its own box, clipped windows included, and then `AUTOTEST overflow total <name> <count>`. `tests/autotest/report-window-classic.txt` uses it to check that no line of the window runs into the next one.

The menu script step `ui inside <id> [<container id>]` logs `AUTOTEST inside <id> <x>,<y> <w>x<h> of <w>x<h>: 1` when the
element's box lies wholly inside the container's box (the screen when no container is named), and `: 0` when any edge falls
outside. The sizes are in pixels, so they change with the window size; `tests/autotest/menu-layout-fit.txt` uses it to keep
the title menu's version text and the Settings footer buttons on screen.
`interface-page-fit.txt` and `interface-page-fit-ingame.txt` use it for the Interface page's footer buttons, element list
and slider values (the span `value-<setting id>` beside each slider) inside the panel.

The menu script step `ui selected <list id>` logs `AUTOTEST selected <id> <text>` with the text of the list's selected row
(`(none)` when no row is selected), and `ui rightedge <id> <id>` logs `AUTOTEST rightedge <id> <x> <id> <x>: 1` when the two
elements' right edges lie within a pixel of each other. `tests/autotest/mission-browser-polish.txt` uses them.

The menu script step `ui battleview` logs the `viewstate` line of the game script, so a menu script can check the view the
menu battle shows. `tests/autotest/menu-battle-zoom-skirmish.txt` and `menu-battle-zoom-campaign.txt` play a match at zoom 2
and game speed 5, return to the menus, and check that the battle behind them shows zoom 1 at its own speed while the
player's game speed option and zoom come back for the next match.

The menu script step `ui battlepan <x> <y> [<speed x> <speed y>]` puts the top left corner of the menu battle's view at a map pixel and pans from there, in map pixels a second, until the game closes. The camera's own way is random, so a test that compares pictures of one place needs it. It logs `AUTOTEST battlepan from <x>,<y> at <vx>,<vy> map pixels a second`, with the place as the map's edges allow it.

`tests/autotest/menu-battle-fence-stability.txt` pans the menu battle over iron fences and saves the frames. `python -I scripts/fence_flicker.py <Screenshots folder> <name> <x0 y0 x1 y1> --pan <vx> <vy>` then follows the crop as it moves and prints its `change`, the mean difference of a pixel from the frame before, and its `pulse`, how far its light and its detail rise and fall. Both are near 0 for a map that keeps its look, and `--max-change` sets a limit; the script header gives the numbers. Without `--pan` it prints how unevenly the picture changes from frame to frame (`jerk`).

The presenter moves the map by whole window pixels at every zoom and `GpuVoxelScale` (`Map_Shift` in `video.cpp`): it rounds the place of the view, the part past a whole map pixel included, to the nearest one. Every present then samples a map pixel at the same point, so the map keeps its look while it moves. The view is off its exact place by half a window pixel at most.

`tests/autotest/ingame-scroll-fence-stability.txt` does the same for a player's scroll in a game at 3840x2160, where the map is shown at 1.5 times its size: it places fence pieces, moves the view one map pixel at a time and saves a picture after each step. `fence_flicker.py ... --steps --max-strong 1.6` prints the share of pixels that change strongly from step to step. The game moves the view by whole map pixels, so point sampling at a zoom that is not a whole number made thin lines thick and thin from frame to frame. While the view moves, and for 150 ms after, the presenter magnifies the map to the next whole multiple and smooths it down, as the menu battle does, and it moves the map by whole window pixels; a still view keeps point sampling.

The `viewstate` step also logs `AUTOTEST viewworld battle <0|1> zoom <z> world <w>x<h> screen <w>x<h>`; `world` is the map area the view shows, in map pixels. The menu battle shows the
rules' `MenuBattleViewHeight` (1080) map pixels of height at any window size, so its `zoom` is the screen's height over
1080 (1.000 at 1920x1080, 2.000 at 3840x2160, 0.667 at 1280x720) and `world` stays the same. `tests/autotest/menu-battle-view-size.txt`
logs it; run it at two sizes with `-Width`/`-Height` and compare the `viewworld battle 1` lines.

### File paths

The steps that take a path fall into three kinds. The table gives how each kind resolves a relative path.

| Steps | Path | A relative path is taken from |
| --- | --- | --- |
| `rules`, `art`, `teamini`, `searchdir`, `truecolourdir` | Read from disk, or a folder the game searches | The folder of the script file |
| `exportshape`, `exportpal`, `extract` (second argument), `syncrec <path>` | Written to disk | The working directory |
| `dumpfile`, `extract` (first argument), `pcxcameo`, `inifile` | A game file name, found the way the game finds its files; not a disk path | Not applicable |

The script's folder is the folder of the path given to `-AUTOTEST=`, which `scripts/run_autotest.ps1` makes absolute. Under that runner the working directory is the build's `bin\Release` folder. An absolute path is used as written. If the script's folder cannot be determined, a relative path in the first row is used as written, so the game resolves it from the working directory.

A relative `rules`, `art` or `teamini` path that names no file beside the script logs `not found` with the full path tried.

### Waiting for conditions

A wait step pauses the script at its line until its condition holds or its timeout passes. The timeout is the optional last argument in the syntax above, in game frames counted from the frame the wait starts. It defaults to 3000 frames, about the length of a win run.

When the condition holds, the log has `AUTOTEST wait done at frame N: <line>` and the script goes on. When the timeout passes first, the log has `AUTOTEST wait timed out: <line>`, and the script still goes on, so the log shows where a run stopped. A line with an unknown type, trigger, house or local variable, or with too few arguments, logs `AUTOTEST wait problem: <reason>: <line>` once when it starts. It then waits until its timeout, as any other wait does.

Each wait adds the frames it took to every later line, so a line keeps its spacing from the wait line. A line ten frames after a wait line runs ten frames after the wait ends:

```text
100 waittrigger Start_Briefing 600
110 move MTNK 100 100
```

If `Start_Briefing` springs at frame 130, the wait ends at 130 and the move runs at frame 140. A timed-out wait counts its full timeout in the same way.

A wait whose own frame has already passed when the script reaches it, because earlier waits pushed the lines before it past that frame, starts counting its timeout when the script reaches it.

A test of the computer player should not log frames, money or cells, since every change to its play moves them. Wait for what the test is about with `waitowns` or `waitlog`, then log it with `owns`, and let the `-Filter` keep only those lines and `wait timed out`. `tests/autotest/advanced-ai-base.txt` does so. A `wait done` line holds the frame, so leave it out of the filter.

## Audio

These steps record and log sound for [AUDIO_TESTING.md](AUDIO_TESTING.md). Test runs start with every volume option
at 0, so raise the ones a test needs with `volume`.

| Command | Effect |
| --- | --- |
| `sounds <0\|1\|2>` | `1` writes each sound effect played to the log. `2` also copies each audio log line into the log with an `AUDIOLOG ` prefix; `0` stops both |
| `audiocapture <name> [rate]` | Records the mix to `AudioTest\<name>.wav` in the user folder and writes the audio log to `AudioTest\<name>.log`. The recording follows game frames, and the run stays silent. The rate is the game frames of one second of sound, the speed setting's own when left out |
| `audiocapture stop` | Ends the recording and the log, and writes the sounds and streams it used, decoded, into `AudioTest\<name>.sounds\` |
| `audiodump <sound\|eva\|file> <name\|*>` | Writes decoded copies into `AudioTest\library\`: a sound list entry's sounds, an announcer line's sample in the current voice, or a stream file. `*` takes every sound or line. The log gets how many were written and how many were not found |
| `volume <sound\|voice\|unitvoice\|music\|movie> <level>` | Sets that volume option, from 0 to 1, as its slider does |
| `soundmix <modern\|classic>` | Sets the player's sound mix option and writes the mix in force, which a sound INI's `[General] SoundMix=` can override |
| `duckeffects <0\|1>` | Sets the player's option that lowers sound effects while EVA or a unit's reply speaks |
| `playsound <Sound> [x y]` | Plays that sound list entry, at the cell when one is given, as a weapon or a building would |
| `music <theme\|number\|stop>` | Plays that score, by name or by its place in the score list, from its start; `stop` stops the music |
| `speak <EVA name>` | Asks for that announcer line |
| `speaknow <EVA name>` | Asks for that announcer line as the radar asks for its incoming-transmission line: STANDARD, with CRITICAL priority |
| `speakas <standard\|queue\|interrupt\|queued_interrupt> <EVA name>` | Asks for that announcer line with that Type in place of its own, as the Play Speech trigger action asks for its line as INTERRUPT |
| `stopspeaking` | Stops the announcer and clears its waiting lines |
| `evatypes` | Writes the declared announcer voices, the position of the one speaking (-1 for none) and its name |
| `evavoice <index>` | Switches the announcer to the voice at that position as the Set EVA Voice trigger action does, and writes `set` or `refused` |
| `evalines` | Writes each announcer line with its priority, type, volume and sample in the current voice, or `-` when it has none |

## Campaign missions

A campaign mission is played by naming it with `run_autotest.ps1 -Campaign -Map ALL01UMD.MAP`. The mission needs a window of at least 800x600, so add `-Width 800 -Height 600`. `-Difficulty 0`, `1` or `2` sets the campaign difficulty to Easy, Normal or Hard; the default is Normal. The game reads that difficulty from the spawn file, so `-Settings` does not change it unless its `[Settings]` section sets `DifficultyModeHuman`.
The mission opens on its loading screen, which prints the briefing; no briefing page follows it, as in Yuri's Revenge, so a script needs no `ui` lines to start. The briefing
movies are skipped in an unattended run. The older scripts still begin with `ui click more` and `ui click resume` lines; with no page to click, each one logs `no such visible element`
and does nothing.

A Red Alert 2 campaign mission does open the briefing page, after the loading screen, and the game waits there for a click on Resume. The script's `ui` steps run on a real-time clock from the start of the process, so a fixed `ui wait` before a click can run before the page has shown whenever loading is slow, as it is with several games running at once. Such a script starts with `ui briefing`: the step waits for the page, clicks More while it is shown, then clicks Resume once that shows, and logs each click as `UISCRIPT briefing: click more` or `click resume`. It gives up after 120 seconds, or the number of seconds written after it (`ui briefing 300`), with `UISCRIPT briefing: no Resume button after N seconds` and goes on to the next step. It logs nothing the regression compares. The older `ui click more` and `ui click resume` lines stay only in the Yuri's Revenge missions, where no page opens.

`ui waitfor <id> [seconds]` waits until a visible screen holds an element with that id, for 20 seconds unless it is given another number, and logs `UISCRIPT waitfor <id>: found` or `not found after N seconds`. Use it, or `ui briefing`, in place of a fixed `ui wait` in front of a click on a screen that opens by itself. `ui waitbutton <label> [seconds]` does the same for a visible button, found by its label (or `#3`, as `ui press` finds it), for a menu whose buttons have no id. `ui waittext <text> [seconds]` waits for text on the screen, found as `ui choose` finds it, such as a game in the LAN list or a player in the room.

`ui waitgame <frame> [seconds]` waits until the match has reached that frame, for 120 seconds unless it is given another number. A match already past the frame when the step begins does not count, so after a click that starts or restarts a mission the step waits for the new one. `ui wait <milliseconds>` also waits until the interface has been drawn once for every 50 milliseconds, so a slow machine gets as far in it as a fast one.

`ui longestpass` starts to time the passes of the interface, and `ui longestpass <milliseconds>` logs `AUTOTEST longestpass under N ms: yes` or `no` for the passes since then, with the longest in a `UISCRIPT` line of its own. Put them around the step that opens a screen to check that the menu does not freeze while it opens.

`ui measure <name> <x> <y> <w> <h>` logs the same `AUTOTEST windowdark` line as the game script's step of that name, for the window as it shows with a menu open. With `maskprobe 2` the window shows the emissive mask, so the line tells whether a menu zeroes the mask under it (`tests/autotest/hdr-mask-menu.txt`).

`tests/campaign/win-<mission>.txt` holds one script for each of the fourteen missions. Each forces what the map's triggers wait for, with `killhouse`, `killtag`, `own` and
`setlocal`, and the mission is won when the log has `AUTOTEST game over frame N: won`. The log also has an `AUTOTEST   sprung` line for every trigger that runs, with the frame it ran in. Every win, loss or defeat a house is flagged for also writes a `Game end: <house> <win|lose|die|defeated> at frame N: <reason>` line, in every game and not only in autotests; the reason names the trigger or team script that called it, or the rule, such as a house that owns nothing.

`tests/campaign/win-<mission>-play.txt` wins the same fourteen missions by orders instead, and so do the Red Alert 2 scripts. The player's objects cannot be destroyed (`DebugInvulnerable`), and nothing is granted, handed over or set by hand: the script builds, moves, enters, captures and attacks with what the mission gives. The one thing it destroys itself is enemy vehicles and soldiers, with `killhouse <House> 3`, which takes only those in sight of the player. The comment at the head of each script says how the mission is won.

`win-all04-remote-refineries.txt` plays Allied 4 the way a player does: it destroys the Yuri base and every unit by type and leaves the two Slave Miners that deployed far from the base. The mission is won with those refineries still standing.

The Red Alert 2 scripts, `tests/campaign/win-ra2-<mission>.txt`, begin with `0 requirera2`, which stops the run at load with an `AUTOTEST error` line and exit code 1 when the mission is not in a campaign list with the `RA2->` prefix. The list OpenYR ships names all of them; `-Mods tests/autotest/ra2-campaigns` gives the same missions from a mod's list, as the CnCNet client's list does.

## Skirmish lobby

`tests/autotest/skirmish-lobby-restore.txt` checks that the skirmish lobby keeps its setup after a
game and after a cancel. A `-Settings` text writes a `[Skirmish]` setup into the settings file: four
players on `XMP03T4.MAP`, which has four start spots. The script opens the lobby and starts a game.
`killhouse Spawn2 0`, `Spawn3 0` and `Spawn4 0` destroy the computers, `skipscore` passes over the
score screen, and the player wins. The lobby opens again, is cancelled, and opens a third time. The
log has three `AUTOTEST lobby` blocks, one for each opening. Each block is an `AUTOTEST lobby map`
line followed by one `AUTOTEST lobby row` line per row, and the three blocks must match.

```text
$s = "[Skirmish]`r`nMap=XMP03T4.MAP`r`nUnits=8`r`nCredits=5000`r`nTech=5`r`nSpeed=3`r`nBases=0`r`nCrates=1`r`nFog=1`r`nBridges=0`r`nRedeploy=0`r`nShortGame=0`r`nEngineer=1`r`nSuperWeapons=0`r`nBuildOffAlly=1`r`nSlot1=0,-1,0,0,0,0`r`nSlot2=3,2,1,2,1,0`r`nSlot3=4,0,2,3,1,0`r`nSlot4=2,-1,3,4,2,0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/run_autotest.ps1 -Build agent19 -Script src-agent19/tests/autotest/skirmish-lobby-restore.txt -Menus -MenuStyle Modern -Width 800 -Height 600 -Seconds 200 -Settings $s -Filter "AUTOTEST lobby|game over|Exception"
```

`tests/autotest/skirmish-lobby-fallback.txt` opens the lobby once and cancels it. Its `AUTOTEST lobby`
block shows what the lobby fell back to. Run it with a `-Settings` text that names a map that is not on
hand, or four rows on a two-start map such as `XMP29U2.MAP`. The lobby then shows the first map on hand,
or two rows.

The unit test `skirmishsetup` (CTest name `skirmishsetup`) restores saved rows onto maps with fewer
start spots and checks the fallbacks for a missing country or start, a kind past the list, and clashing
colors and starts. It needs no game data.

`tests/autotest/lobby-modes.txt` runs with the test mod in `tests/autotest/lobby-modes`, which declares made-up game
modes and options in the CnCNet client's files ([LOBBY_MODES.md](LOBBY_MODES.md)). It picks a mode and an option in
the skirmish lobby, starts the match, and logs that the mode's forced option, its launch key and both overlays took
effect. `tests/autotest/lobby-modes-mo.txt` takes pictures of the lobby with Mental Omega's own files; its header says
how to make the mod folder. The unit test `lobbymodes` checks the reading, forced options, launch keys, overlay order
and merge of declaration text written for it.

`tests/autotest/menu-multiplayer-modern.txt` and `menu-multiplayer-classic.txt` walk the title menu's Multiplayer entry in each menu style (the menu, the CnCNet page, Network, Back), with a `ui shot` of each; `menu-multiplayer-keys.txt` does the same from the keyboard. Run them at 1920x1080 and at 3840x2160 for the screenshots.

`tests/autotest/map-picker.txt` opens the map picker from the skirmish lobby, searches, filters by player count, orders by players, walks the list with the keys and picks a map with Enter, with a `ui shot` after each step. `tests/autotest/cncnet-room-ui.txt` opens the same picker from a hosted CnCNet room; its header gives the stand-in command. `tests/autotest/cncnet-room-screens.txt` walks the CnCNet game list, a guest room and a hosted room with a ready guest bot, picks a player for Remove and opens the picker, with a `ui shot` at each step. A `ui set` step with only a text box's id empties the box.

`tests/autotest/skirmish-lobby-polish.txt` fills the skirmish lobby up to eight seats and opens the colour picker and the map picker, `lan-lobby-polish.txt` walks the Network games list and a hosted LAN lobby (Start with nobody joined, the colour picker, the map picker), `cncnet-offline-polish.txt` shows the CnCNet pages with no server to reach, and `cncnet-host-polish.txt` hosts a CnCNet room against the local stand-in (its header gives the command). Each takes a `ui shot` per state; run them in both menu styles at 1280x720 and 3840x2160 and look at the pictures.

Two copies on one PC do not see each other's LAN games: the second takes the next free port and broadcasts to it. Start the copies with the environment variable `OPENYR_LAN_MEET=1`: each broadcasts to the ports the first eight copies take and drops only the packets from its own port, so up to eight copies meet in any order. `lan-guest-polish-host.txt` and `lan-guest-polish-guest.txt` use this to show a LAN lobby as a guest; their headers give the two commands, and the guest needs its own build folder (`-Build agent560`, a copy of `agent56`'s `bin\Release`) because runs of one build take turns.

A run under `-AUTOTEST` binds 127.0.0.1 alone for its LAN lobby, match and tunnel sockets, and the LAN lobby broadcasts to 127.255.255.255, so a new test folder raises no firewall prompt and no other PC sees the game. A normal game binds every address as before.

## Solo skirmish

A skirmish with no computer player is a solo game: the person plays alone, and the game does not end
because no opponent exists. The scripts below pass `-AIPlayers 0` unless they say otherwise.

- `tests/autotest/skirmish-solo-spawn.txt` plays a skirmish from a launch file to frame 3000. The log has no
  `AUTOTEST game over` line before the quit at frame 3010.
- `tests/autotest/skirmish-solo-lobby.txt` starts the same game from the skirmish lobby. It runs with `-Menus`
  and `-Settings` set to a `[Skirmish]` section with `Slot2=0,-1,1,0,0,0`, which opens the second row.
- `tests/autotest/skirmish-solo-defeat.txt` defeats the person, and the log has `AUTOTEST game over frame N: lost`.
  With `CoachMode=yes` under `[Settings]` in `-Settings`, the same script checks the coach mode run.
- `tests/autotest/skirmish-solo-score.txt` wins the game with the Win Mission cheat, which needs
  `DebugMode=yes` under `[Options]`, and `tests/autotest/skirmish-solo-lose-score.txt` loses it. Both carry
  the game over on to the score screen with `continuewin` or `continuelose`, and the log has
  `AUTOTEST score screen shown`. The score then closes by itself. With a `keepscore` line its window stays open, so
  that `ui` steps can read it and press its buttons (`skirmish-score-stays.txt`, `mission-score-window.txt`).

`tests/autotest/skirmish-1v1-win.txt` checks the rule for a game with a computer player: run with `-AIPlayers 1`,
destroying the computer house (Africans with the default `-AICountries`) ends the game with
`AUTOTEST game over frame N: won`.

## Saving and loading

`command QuickSave` writes `QUICKSAVE.SAV` in the `Saved Games` folder of the user directory, and `command QuickLoad` loads it. The steps after a load run
in the loaded game, so a step whose frame lies between the save and the load, written once before the load and once after it, runs in both. A save made while the scenario's input is
locked writes nothing and logs nothing. A trigger's `LOCK_INPUT` action locks the input until an `UNLOCK_INPUT` action runs, and ALL01UMD.MAP locks it from its start until
about frame 1500. The log has `SAVING GAME [<file> - <description>]`, then `... - Complete`, and `LOADING GAME [<file>]` for a load. A save's description is `Quick Save: `
or `Auto-Save N: ` followed by the mission's name from its `UIName=` in `MISSIONMD.INI`.

Timed saves are off in a run started with `-SPAWN`, which `run_autotest.ps1` always passes, unless the `SPAWN.INI` it uses sets `AutoSaveGame=` to a number of frames. The script
writes its own `SPAWN.INI` without that key, so a timed save needs `-SpawnIni <file>` with the key added to its `[Settings]` section. The saves are then written as
`AUTOSAVE1.SAV` through `AUTOSAVE5.SAV`. A launch file's value replaces the player's `AutoSaveInterval` ([spawn-ini](../manual/content/formats/spawn-ini.md#automatic-saves)).

## Choosing the player's country

`run_autotest.ps1 -Country <index>` plays the player as that country, numbered by its place in the rules' `[Countries]` list. The stock list is `0` Americans (the default), `1` Alliance (Korea, which builds the Black Eagle), `8` Russians and `9` YuriCountry. The index is written as `Side=` in the generated `SPAWN.INI`, the same key a launch file uses for the player's country. The player's units and the start are the country's own: a Soviet player deploys `SMCV`, not `AMCV`. `-AICountries` still sets the computer players' countries.

## Comparing builds

`hash` covers what decides play: each structure, vehicle, aircraft and soldier's position, facing,
strength, mission, limbo state and owner, each house's credits, and the scenario's random-number
state. Logging it does not change the game. Run the same script, map and seed in two builds; the
first frame whose hash differs is where their gameplay diverged. A script that starts with
`1 hash 60` logs once a second at 60 game frames a second.

## Values read before they are set

A member, local or array element that nothing sets holds whatever was in memory. Two copies of a network match can then differ, and a save can hold noise. With `OPENYR_MEMORY_FILL=<byte in hexadecimal>` in the environment, every block from `operator new` starts filled with that byte, and so does 256 KB of free stack ahead of each frame's logic (`code/memfill.cpp`). Without the variable nothing is filled.

`python -I scripts/memory_fill.py --bin <build>/bin/Release --work <folder>` plays each of its scenes with fill `00` and with fill `CD` and compares the two runs: the `hash` of every fourth frame, `statecrc`, `typecrc`, and the `statedump` of a few frames. Every line should say `same`. A value that differs is listed with its class and the source line that saves it; set it in the constructor. The scenes are skirmishes and campaign missions of the stock game and of Mental Omega, and two of them grant units of every kind and every stock superweapon. `--only <regex>` picks scenes, `--slots <n>` sets how many games play at the same time, and `--repeat` plays the same fill twice, which shows what differs for another reason.

Memory from `malloc`, static objects and locals deeper than 256 KB are not covered, and neither is a value that the game reads but never saves, unless it changes one of the checksums.

## Pacing

The game must play the same at any frame pacing: a frame that takes longer, the draws between frames, and the fast-forward cheat change only how fast the frames come. `tests/autotest/pacing-determinism.txt` and `pacing-determinism-fast.txt` play one skirmish both ways and log the `hash` every 4 frames; their header gives the runs and the `scripts/compare_digests.py --hash` comparison, which should print `identical`. Both turn on `syncrec`, so a log line names the code if something changes the game outside a frame's logic.

`GameSpeed` is part of the game rather than the pacing. As in Yuri's Revenge, it scales the rate of some animations, such as infantry idle animations, and so it changes when those objects act. To compare pacing, keep `GameSpeed` the same in both runs and use the fast-forward cheat (`command DebugFastForward` with `DebugMode=yes` under `[Options]`) for the fast run.

## Camera

The game must also play the same whatever the camera shows, because each player of a network game has their own view and zoom. `tests/autotest/camera-determinism-still.txt` and `camera-determinism-moves.txt` play one match at 3840x2160, the second with `zoom` and `view` steps; their header gives the runs and the `scripts/compare_digests.py --hash` comparison, which should print `identical`.

A cell outside the map array, such as `CELL_NONE`, gives the map's one shared off-map cell. Drawing the map view also reaches that cell and changes its location. The main loop puts back the location game logic last left at the start of each frame's logic (`Restore_Off_Map_Cell_Location` in `code/map.cpp`), so a unit that keeps that cell as a destination or target plays the same whatever the view drew. A location that any other code outside a frame's logic gives that cell is dropped the same way. `syncrec` does not catch reads of that cell, because they happen inside a frame's logic. A save keeps that location, so a destination on the cell points at the same place after a load; `save-offmap-cell.txt` and `save-offmap-cell-nosave.txt` check it.

`camera-determinism-fog-still.txt` and `camera-determinism-fog-moves.txt` play the same pair with fog of war on. The fog, the fogged structures the player remembers and the deselection of units that fall under fog follow the local player, and game logic must not read them.

Each copy of a network game also keeps the shroud and fog of every human house, and every copy must keep the same copy of each, because game logic reads them. Code that changes a house's shroud in game logic must not ask about the local player (`PlayerPtr`, `Is_Player_Control()` outside a campaign): use `Player_View()`, `Is_Player_View()` or `Is_Ally_Of_Player_View()` instead. `tests/netsync/gap-shroud-side-a.txt` and `gap-shroud-side-b.txt` log `shroudhash` on both copies of a match with a gap generator; the lines of the two logs must be the same. `gap-shroud-units-side-a.txt` and `gap-shroud-units-side-b.txt` do the same on a flat map while one player's units enter and leave the other's gap. They also catch drawing code that changes what game logic reads: drawing an aircraft's shadow once moved the aircraft off the map and back, which revealed it on the copy whose screen showed it.

## Comparing presented frames

`presentdigest 1` logs one line at each present that reaches the presenter:

```text
PRESENT_DIGEST frame 1234 present 56 hash 9c1f0a2b3d4e5f60 layer none
```

- `frame` is the game frame when the present is made.
- `present` counts the logged presents from 0, starting when the step runs.
- `hash` is a 64-bit FNV-1a hash over 8-byte words of every row of the visible frame, as the presenter receives it. A present that uploads nothing still hashes the frame. The UI overlay is not hashed.
- `layer` is a hash of the map layer rows the presenter draws under the frame, as a zoomed view does. It is `none` when no layer is drawn.

When no map layer is drawn and the frame's map area still holds the layer key, the present also logs `AUTOTEST present keyed N pixels without map layer`, with N the number of keyed pixels in that area. The presenter shows those pixels as magenta, so the line should not appear in a correct run. After a zoom change drops the layer, a present before the next map draw shows the last map picture under the key (up to two seconds), so a slow first draw does not show magenta; that present logs `layer none` and no keyed line. `tests/autotest/scripted-camera-zoom-present.txt` checks for it.

A present that the refresh interval skips is not logged. Set `FrameRateLimit=0` under `[Video]` in `RA2MD.INI` to log every present; the default follows the display's refresh rate.

Presents also come from the message loop between draws, for example when the mouse pointer or the sidebar
changes, and those change with the clock. Two runs of one build can therefore differ in their present lines.
Use the draw digest below to compare the map view.

## Log lines in every game

Most test probes print only in a run started with `-AUTOTEST`, and their lines start with `AUTOTEST`. The events below print a line in every game, with no `AUTOTEST` prefix:

| Prefix | Printed for |
|---|---|
| `Shrapnel:` | each shrapnel piece thrown at a target |
| `Slave:` | each slave ore unload, deploy, pack-up and free |
| `Disk laser:` | each disk laser charge and strike |
| `Spawn:` | each spawned unit launched |
| `Rocket:` | each rocket explosion |
| `AICapture:` | each AI capture roll |

The test scripts in `tests/autotest/` filter on or expect the `Slave:` and `Disk laser:` lines (`slave-*.txt` and `floating-disc-force-attack.txt`). No script there mentions the other four. A normal game writes all six, so keep only the lines a run needs with `-Filter`, for example `-Filter "AUTOTEST|Slave: |Exception"`.

## Listing map draws

`drawprobe 1` counts every lock of the map view during the pass that draws objects and their overlays, and every blit into it. `drawprobe 0` logs the counts and stops:

```text
DRAW_PROBE count 125746 stack 0002f1a3 00056c10 ...
DRAW_PROBE_BLIT count 252190 pixels 1016212261 kind class RLEBlitTransXlatAlphaZRead<unsigned short>
```

- A `DRAW_PROBE` line gives how many locks came from one call stack, most frequent first, as the return addresses of up to six callers relative to `OpenYRGame.exe`. Add the image base 0x400000 and pass them to `llvm-symbolizer --obj=OpenYRGame.exe` with the build's `OpenYRGame.pdb` to get the functions. The stacks are recorded on Windows only.
- A `DRAW_PROBE_BLIT` line gives the number of blits of one blitter type and the clipped pixels they covered.

## Comparing map draws

`drawdigest 1` logs one line each time the map view is drawn:

```text
DRAW_DIGEST frame 1234 draw 56 hash 9c1f0a2b3d4e5f60
```

- `frame` is the game frame of the draw.
- `draw` counts the logged draws from 0, starting when the step runs.
- `hash` is the same 64-bit hash over the map view's pixels (`TacticalRect`) after the objects and their overlays are drawn, before the sidebar, panels and buttons. When the view is zoomed, it hashes the part of the map's own surface that the screen shows, which is the whole view except during a zoom glide.

The number of draws in a game frame depends on the clock. With `RenderFrameRate=0` the game draws the map again while more than 10 ms of the frame are left, and a `windowshot` step draws it once more; with `RenderFrameRate` above zero the draws between game frames also show moving objects part of the way along their moves. `drawdigest 2` leaves out a draw whose game frame and hash equal the line before it. With `RenderFrameRate=0` every draw in a game frame shows the same picture, so two runs of one build then give the same lines, and a second line for one frame means a draw showed another picture, such as a `windowshot` redraw that differs from the frame's own draw.

`scripts/compare_digests.py` compares the lines of two logs, draw lines by default and present lines with `--present`:

```text
python -I scripts/compare_digests.py run-a.log run-b.log
python -I scripts/compare_digests.py --present run-a.log run-b.log
```

It pairs the lines by frame and by their order within that frame, so a line missing from one log does not shift the rest. It prints the number of lines in each log, the first differing line, and the first line that only one log has. Exit codes: `0` when every line in both logs matches; `3` when a hash or layer differs, or a line is in one log only; `4` when the logs share no line; `1` for a usage or read error.

`tests/autotest/digest-large-battle.txt` runs the large battle with both steps on. `tests/autotest/digest-aircraft.txt` does the same for 20 flying Orcas.

## Two-copy sync test

`scripts/run_netsync.ps1` runs two copies of one build as a two-player match over 127.0.0.1. It then reports whether the copies stayed in step. Both copies run hidden and muted, with no movies and no question about sending problem reports. `-GameExe` names the `OpenYRGame.exe` to run and `-DataDir` the Yuri's Revenge folder that holds the game data; the runner only reads that folder.

```text
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/run_netsync.ps1 -GameExe build\bin\Release\OpenYRGame.exe -DataDir "C:\Games\Yuri's Revenge" -Seconds 400
```

Each copy starts with `-SYNCLOG`, which writes one line to its debug log for every game frame:

```text
SYNC frame 400 crc 6134918a
```

The value is the frame check value the network already compares. A copy writes it into the frame info it sends, and the other copy checks it. While the copies agree, their logs hold the same value on every frame. The check value covers the position and facing of each infantry, unit and building, the position and type of each map and logic object, and the scenario's random-number state. It does not cover credits or other house state; the `hash` command does. The same log also has one `HOUSE_SYNC` line per house each frame, with its credits, tiberium value and build state, so a desync can be traced to house state. Each frame also has one `SYNC_DRAWS frame N draws D digest H` line. `D` counts the scenario's random draws since the previous frame's line, and `H` hashes their values and call sites. Equal lines mean equal draws, so the first differing `SYNC_DRAWS` line gives the first frame whose draws differ. With `-SYNCLOG`, each copy also writes timing and order lines; [NETCODE.md](NETCODE.md) gives their format.

The runner reports:

- the ticks each copy played, with its first and last frame;
- whether either copy reported an out-of-sync game, and the report files it wrote;
- the first frame whose check values differ;
- when a desync was reported, the first differing lines of the two out-of-sync reports, from the houses section on.

The exit code is `0` when the copies agree on every common frame, `3` when they disagree or a desync was reported, and `4` when the copies share no frame.

| Parameter | Default | Effect |
| --- | --- | --- |
| `-GameExe` | required | The `OpenYRGame.exe` both copies run |
| `-DataDir` | required | The Yuri's Revenge folder with the game data |
| `-WorkDir` | `netsync` beside `OpenYRGame.exe` | Holds each copy's user folder and the relay log |
| `-Map` | `XMP29U2.MAP` | The skirmish map |
| `-Seconds` | `120` | How long both copies run before the runner stops them |
| `-AI` | `2` | Computer players, seated the same way on both copies |
| `-AICountries` | the game's choice | Countries for the computer players in seat order, such as `5,6` |
| `-ScriptA`, `-ScriptB` | none | An autotest script for one copy |
| `-Seed` | `1` | The match seed, the same on both copies |
| `-PortA`, `-PortB` | `24601`, `24602` | The loopback ports the copies listen on. Without any port parameter, a run moves all its ports up by 100 while another run or program holds them |
| `-InterfaceStyle` | `Classic` | The in-game interface style both copies run, `Classic` or `Modern` |
| `-HudFramework` | off | Turns `HudFramework` on in both copies, so the HUD documents run during the match; with `-InterfaceStyle Modern` the radar is also drawn at screen resolution |
| `-KeepDir` | none | A folder that receives both debug logs and any out-of-sync reports |
| `-ForceDesyncB` | `0` | Corrupts side B's check value at that frame, as `-DESYNCTEST=` does, to test the detection |
| `-ThirdSeat` | off | Adds a third human seat, side C, that joins sides A and B. `-PortC` (`24603`) is its port, `-ScriptC` its script and `-ForceDesyncC` corrupts its check value at that frame. Runner style only |
| `-HostLast` | off | Seats the host copy in the highest seat and the other copy in seat 0 |
| `-GameMode` | `0` | Writes `GameMode` into both launch files, the index of the mode in `MPModesMD.ini`. 0 writes no key, so the match plays Battle |
| `-ColorRGBA`, `-ColorRGBB` | stock colours | Free player colours as `r,g,b` for side A and side B |
| `-FrameSendRate`, `-MaxAhead`, `-Protocol` | `0`, `0`, `-1` | The host's network timing choice, written into both launch files. 0 (and -1 for the protocol) writes no key |
| `-GameSpeed` | `1` | The game speed both launch files write, 0 (fastest, 60 FPS) to 6 (10 FPS) |
| `-AutoSaveInterval` | `0` | Writes `AutoSaveInterval`, so the match saves itself every so many frames. Runner style only |
| `-MeasuredMaxAhead`, `-StartRoundTripMs` | off, `0` | Write `MeasuredMaxAhead=yes`, and the lobby's round-trip estimate `StartRoundTrip`, as the built-in CnCNet lobby does. Runner style only |
| `-PacketLog` | off | Starts the copies with `-PACKETLOG` and ends the run with the cause of each wait, from `scripts/packet_waits.py`. With `-Tunnel` it also checks the answers against the packets the relay dropped |
| `-EvenPacing` | off | Writes `EvenPacing=yes` for the copies, see [Even pacing](NETCODE.md#even-pacing) |
| `-Width`, `-Height` | `640`, `480` | The frame size both copies run at |
| `-SpawnStyle` | `Runner` | `CnCNet` writes the launch files the way the CnCNet client does, as [CnCNet style and tunnels](#cncnet-style-and-tunnels) describes |
| `-Tunnel` | off | Routes both copies through a local tunnel, with a bridge for each copy and a relay |
| `-TunnelIdA`, `-TunnelIdB` | `1001`, `1002` | The copies' tunnel numbers. Each is nonzero, and the two differ in their low 16 bits |
| `-BridgePortA`, `-BridgePortB`, `-RelayPort` | `24651`, `24652`, `24650` | The loopback ports of the two bridges and of the relay |
| `-LatencyMs`, `-JitterMs` | `0`, `0` | Delay added to each datagram on the relay hop. Jitter adds a random amount from minus to plus its value, so datagrams can arrive out of order |
| `-LossPercent` | `0` | Percentage of relay hops dropped |
| `-RelaySeed` | `1` | Seed for the jitter and the loss |
| `-RelayBuffer` | `1024` | The largest envelope the relay accepts; see below |

`tests/netsync/` holds one script per side for each map the test has been run on (`xmp29u2-side-a.txt` and `xmp29u2-side-b.txt` for `XMP29U2.MAP`, and the `xmp01t4` pair for `XMP01T4.MAP`). Pass them with `-ScriptA` and `-ScriptB`.

`python -I scripts/tick_gaps.py <log A> <log B>` lists the longest times between two game frames of each kept log, with the menus and saves logged inside each. `menu-open-side-a.txt` opens the pause menu and the settings for it.

A record for an object with no mission matters to this test. `MissionClass::Current_Mission_Control` returns a record of fixed values for `MISSION_NONE` (-1), as gamemd reads them: gamemd indexes its table with -1 and has no bounds check (`TechnoClass::GetMissionControl`, 0x005B3A00, returns `0xA8E3A8 + mission * 32`). The 32 bytes below the table, from 0xA8E388, belong to other globals. `NoThreat`, `Zombie`, `Recruitable` and `Paralyzed` sit at 0xA8E38C to 0xA8E38F, which no instruction addresses, and the section is zero there at load, so they are off. `Retaliate` and `Scatter` read the vtable pointer of a global object at 0xA8E390, so they are on. `Rate` and `AARate` read that object's capacity and count as denormal doubles, so the frame delay is zero. `MissionRules::NoMission*` holds these values, and `manual/changes/mission-none-threat-record.md` describes the effect. Memory before the table can differ between two copies, so a lookup there would let a target scan accept an object on one copy and reject it on the other. `xmp29u2-side-a.txt` and `xmp29u2-side-b.txt` stay in sync for 17,267 to 17,868 ticks.

Each copy has its own user folder, `side-a-user` or `side-b-user` in the work folder, with its own `SPAWN.INI`. The copy named `SyncA` is the host, and `SyncB` joins it. The runner seats two people, then the computer players, in the same order on both copies.

- `[Settings] BindAddress=127.0.0.1` makes each socket listen on loopback only, so nothing listens on the network.
- The runner writes `0 log NETSYNC_SIDE_A` (or `_B`) as the first line of each copy's script, and finds each copy's debug log by that marker.
- Both copies write to the build's `Debug` folder. Each run deletes the `DEBUG_*.LOG` and `SYNC_*.LOG` files there first, so use `-KeepDir` to keep a run's logs.
- Runs of different builds can run at once, so each port a run uses is held by a machine-wide lock for the run. A run given no port parameter moves all of its ports (game, third seat, relay and bridges) up by 100, up to 15 times, until none is locked or bound. A run given a port waits for that port instead. If a copy still fails to bind its port, the runner prints `RESULT: PORT IN USE` and exits with `1`: the other copy would otherwise play whatever program answers on the peer port and report a desync.
- Runs of one `OpenYRGame.exe` take turns. The runner holds two of four game slots that every runner on the machine shares, so at most four copies run at once.

### The harness in a network game

A script can change a game or show what a player should not see: `reveal` lifts the shroud, `credits` and `spawn` change the match, and `census` lists another player's money and units. Every step has one of three classes, set in `code/autotestgate.cpp`:

- View steps read or log this copy's own view, or change only local presentation and settings: the camera, the zoom, the sidebar options, audio, screenshots, selection, hashes and the draw checks. They run in every game.
- Event steps queue an event that every copy executes, or send the keyboard or mouse input a player could give. They run in every game. The next section lists them.
- State steps change the game on this copy alone, or read what only another player may see. They include `enemy`, `hurtat`, `hurt`, `damage`, `kill`, `elite`, `rule`, `price`, `runtrigger`, `reinforce`, `census`, `houses`, `killcounts` and `radarall`.

A State step runs in a network game only when every player runs the harness. The peer check ([NETCODE.md](NETCODE.md#peer-check)) carries whether each copy has `-AUTOTEST` active. After it has passed, with every other player reported and all of them matching this copy, State steps run as they do in a local game. In a game without a peer check, such as a LAN lobby game, or when another player runs a build that sends no report, they are refused with an `AUTOTEST refused <step>` line in the log. A game where one player runs the harness and another does not does not start. The netsync runner starts both copies with a script, so its tests are not affected.

A step that is in no class is refused as a State step, so a new step needs an entry in one of the three lists. `tests/autotestgate` fails when a step registered in `autotest.cpp` has no class. Outside a network game, and in a network game with no other player such as one the `lansession` step makes or the replay of a match, every step runs.

The steps of each class:

| Class | Steps |
| --- | --- |
| View | `cameopcx`, `graphic`, `lighting`, `maphelp`, `scenarios`, `seatflh`, `presentdigest`, `drawdigest`, `gpureplay`, `gpucheck`, `drawkeycheck`, `drawpurecheck`, `renderitemcheck`, `renderscene`, `uploadcheck`, `exactvoxelcheck`, `exactvoxels`, `keptgroundcheck`, `keptground`, `heldmessagescheck`, `heldmessages`, `layerkeep`, `maskcheck`, `maskprobe`, `gpushadowcount`, `gpudrawcount`, `gpuatlas`, `gpuarena`, `gpufallbacks`, `gpucullcheck`, `gpubatchcheck`, `keptdrawcheck`, `drawprobe`, `hutaction`, `weapons`, `weaponkeys`, `weaponinfo`, `weaponrange`, `typedump`, `shape`, `shapechanges`, `canbuild`, `hotkey`, `binding`, `scheme`, `bind`, `camera`, `tab`, `modes`, `sidebarbuttons`, `placement`, `placementmarks`, `modsig`, `findscenario`, `hostmap`, `stockcheck`, `previewtime`, `psoffset`, `particlepalette`, `triggerlog`, `dumpfile`, `mixof`, `superbar`, `sidecounters`, `planning`, `planstate`, `select`, `selectadd`, `selectany`, `selectowners`, `view`, `panview`, `windowmove`, `windowresize`, `shroudhash`, `shotlog`, `follow`, `ini`, `speak`, `speaknow`, `speakas`, `stopspeaking`, `evalines`, `evafile`, `evatypes`, `evavoice`, `musicstage`, `musicscan`, `musicmode`, `musiclist`, `musicopen`, `maps`, `inifile`, `pcxcameo`, `truecolour`, `truecolourdir`, `extract`, `exportshape`, `exportpal`, `versus`, `typesounds`, `cratesounds`, `pickable`, `helptext`, `cellpixel`, `previewcell`, `radarcell`, `overlayradarcolors`, `dirtyarea`, `hoverat`, `pips`, `pickat`, `schemes`, `lobbycolors`, `detaillog`, `cameos`, `queuestate`, `prereqs`, `selected`, `fullname`, `combatfirst`, `record`, `fps`, `sounds`, `firelog`, `logicailog`, `audiocapture`, `audiodump`, `volume`, `soundmix`, `duckeffects`, `playsound`, `music`, `movie`, `ranking`, `skipscore`, `zoomlevel`, `gpumemory`, `layercheck`, `layerpaint`, `layerpainted`, `layerdrop`, `devicelost`, `devicestate`, `minimised`, `texturecheck`, `mapbuffers`, `spareplanes`, `zoom`, `interfacescale`, `wheel`, `viewstate`, `shellmaps`, `options`, `windowshot`, `blendshot`, `blendprobe`, `drawnpath`, `windowcompare`, `windowdark`, `windowred`, `laserpin`, `glideclock`, `overlaypresent`, `scriptedzoom`, `defencerange`, `flyingtexts`, `insignia`, `objectpips`, `objectdraw`, `sidebarcounters`, `supportpowerstab`, `cameoplates`, `supertab`, `interfacestyle`, `existflags`, `tabfit`, `sidebarrows`, `msgpanel`, `superlabel`, `scriptzoom`, `typecrc`, `hashparts`, `perflog`, `perfoverlay`, `perfwindow`, `slowdraws`, `drawstats`, `drawevents`, `missiontext`, `glyphs`, `showfps`, `fpslayout`, `fpscolumn`, `msgedge`, `pace`, `paceprobe`, `uploadverify`, `keyrect`, `stretchprobe`, `hash`, `hashcheck`, `statecrc`, `objectcrcs`, `log`, `searchdir`, `loadshot`, `loadsteps`, `typesread`, `quit`, `cameradir`, `commandbuttons`, `commanddisable`, `gpurefuse`, `huddrag`, `hudart`, `hudclasses`, `hudfont`, `hudframework`, `hudlayout`, `replayskip`, `watchpage`, `watchview`, `watchmenu`, `watchscroll`, `watchstats`, `hudmove`, `hudpreview`, `debugconsole`, `debugview`, `debugparts`, `hudrevert`, `hudtexts`, `message`, `messageclose`, `messageedit`, `messagelines`, `minimap`, `panelframes`, `panelparts`, `powerbar`, `radaranim`, `radarping`, `radarwell`, `reducemotion`, `sidebarstate`, `timerlines`, `tooltip`, `tooltips`, `planplaces`, `radarscan`, `housenames` |
| Event | `hutclick`, `wpsend`, `cursor`, `stop`, `strikeobj`, `groupmove`, `groupstrike`, `key`, `hold`, `release`, `winkey`, `wintype`, `alliance`, `sell`, `repairon`, `superbarclick`, `superbarfire`, `poweroff`, `rally`, `rallyclick`, `beacon`, `primary`, `command`, `produce`, `place`, `placeat`, `move`, `order`, `attack`, `strike`, `moveonto`, `attackmoveobject`, `attackmovecell`, `planmove`, `planguard`, `forceattack`, `click`, `windowclick`, `commandbutton`, `windowdouble`, `windowpress`, `windowrelease`, `windowobject`, `windowcell`, `xbutton`, `mapclick`, `spy`, `fire`, `clickcell`, `clickcameo`, `cameopress`, `rightdrag`, `hudclick`, `windowrightclick`, `takeover`, `closewindow`, `matchsave`, `matchload` |

Every other step is a State step.

### Orders in a network game

In a network game (`Session.Type` is `GAME_IPX` or `GAME_INTERNET`), a step that gives an order queues it as an event, as a player's click does, so the other copy applies it too. `move`, `attack`, `rally`, `sell`, `repairon` and `poweroff` queue their event in every game. Outside a network game, `strike` and `strikeobj` change the object directly.

| Steps | In a network game |
| --- | --- |
| `produce`, `place`, `primary`, `stop`, `order`, `command DeployObject`, `clickcell`, `fire` | Already queue events, as the sidebar and the map clicks do |
| `move`, `attack`, `strike`, `strikeobj`, `rally`, `sell`, `repairon`, `poweroff` | Queue an event: a mission for each object, an archive target, a sale, a repair or a power-off |
| `clickcameo` | Presses the visible cameo as a click does, so the cameo's own events are queued |
| `planning 1`, `planning 0` | `planning 1` sets this copy's mode only. Orders given while the mode is on are recorded as planned orders, and `planning 0` queues the commit that starts them |
| `beacon place x y`, `beacontext <text>` | Queue the beacon event: a placement on the cell, or the text of the selected beacon. `beacon select x y` and `beacon delete` change this copy's selection, and `beacon delete` queues a removal only for a beacon the player owns |

A State step that changes an object or a scenario value without an event changes this copy only. A network test that runs one on a single copy gets a desync: with `1000 own E1 60 60` on one side only, the runner reports a desync at frame 1000. Use State steps in a netsync script only on both copies. `select`, `view`, `follow`, `record`, `log`, `canbuild` and `planstate` are View steps and do not affect the other copy; `dump`, `where`, `census` and `supers` only read state, but they show other players' objects, so they are State steps.

The out-of-sync comparison is positional: it compares line N of one report with line N of the other. One object that appears only on one side shifts every line after it, so read the first difference, not the whole list.

`-ForceDesyncB` is the check that the runner detects a desync. With `-ForceDesyncB 400`, the first mismatching tick is 400 and the runner exits with `3`.

### Saved and loaded matches

`scripts/match_saves.py` plays the cases of `tests/savedmatches` with two or more copies on 127.0.0.1: a match that is saved, loaded while it runs, or resumed later from a launch file, by the same people or by others. After each load it compares the check value, the random draws and the money of every house in every frame between the copies, and where a case has `again` also with the frames played before the load. The head of the script describes the case files.

```
python -I scripts/match_saves.py --game build/bin/Release/OpenYRGame.exe --data <game data folder> --only resume
```

### Different mods and the peer check

`-ModB <folder>` starts side B with `-MOD=<folder>`, so the two copies run different mods. `-PeerCheckA` and `-PeerCheckB` write the `PeerCheck` key (`Refuse`, `Warn` or `Off`) into a copy's launch file; `Off` makes that copy behave like a build without the [peer check](NETCODE.md#peer-check). The `[PeerCheck]` lines in each copy's debug log show what it learned. `tests/autotest/peer-check-mod` is a mod whose rules overlay changes one cost. `-DelayB <seconds>` starts side B that much later, as a slower PC opens its network later. A copy whose script has `ui` steps shows the message box of a refused launch, so `tests/netsync/peer-check-box-side-a.txt` and `-side-b.txt` can press its OK. With `-ModB tests/autotest/peer-check-mod`, side A refuses the start and both copies exit without playing a frame; with `-PeerCheckB Off` as well, side A logs side B as unknown and the match runs.

### CnCNet style and tunnels

`-SpawnStyle CnCNet` writes the launch files the way the CnCNet client writes them, for the keys whose values are known. `UIGameMode`, `BroadcastedGameOptionValues` and `GamePackageVersion` are placeholders, `GameID` is a placeholder, and `MapSHA1` is empty. The client copies the map to `spawnmap.ini`; here `Scenario` names the map in the game data instead. Each copy gets `-SPAWN` as the client passes it, plus the harness switches `-DATADIR`, `-USERDIR`, `-WIN`, `-MULTIINSTANCE` and `-AUTOTEST`. The sync log comes from `SyncLog=yes` in `RA2MD.INI`, not from `-SYNCLOG`. A direct copy gets `BindAddress=127.0.0.1`, which the client does not write, so the copy listens on loopback only.

`-Tunnel` starts `scripts/cncnet_tunnel_relay.py` with `python -I`. The script runs one bridge per copy and one relay on 127.0.0.1. A bridge wraps each game datagram in an 8-byte envelope and sends it to the relay. The relay forwards the envelope to the bridge of the peer that the envelope names. The relay stops after `-Seconds` plus three seconds and prints a summary line with its counters, which the runner repeats.

Two results from testing set the limits of a tunnel run:

- In tunnel mode the game's socket binds an ephemeral port on every address. The engine ignores `BindAddress` there, so the runner's listing shows `0.0.0.0`.
- A game datagram is at most 1016 bytes: the server's 1024-byte buffer less the bridge's 8-byte envelope. The game does not send a larger datagram in tunnel mode and logs each refused size once. Global-channel packets carry only the bytes their command reads, so the largest one is 1016 bytes on the wire. A relay with a 1024-byte limit therefore passes every datagram, and the tunnel runs use `-RelayBuffer 1024`. Before this limit, every global-channel message was 1076 bytes and a 1024-byte relay dropped them all. Whether the real server drops or truncates an oversized datagram is not confirmed.

Check the relay's routing before a match:

```text
python -I scripts/cncnet_tunnel_relay.py --self-test
```
