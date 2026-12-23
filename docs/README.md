# Documentation

Player and modder documentation is under [manual/](../manual/README.md). This folder holds the guides for testers and for developers. When a guide already covers a subject, link to it instead of copying the same facts.

## Players and testers

- [Play-test notes](TESTERS.md): installing a play-test build, the settings and cheats testers use, what to try, known issues and how to report a problem.
- [OpenYR on Linux](LINUX.md): the experimental Linux package, which runs the Windows game through Proton or Wine, and what has been tried.
- [Build history](BUILD_HISTORY.md): what changed in each build before the current one.
- [The launcher and beta updates](LAUNCHER.md): `OpenYR.exe`, the update check, the `OPENTS.INI` keys and switches it reads, and the release assets.
- [The game files window and the setup](INSTALLER.md): the window that shows which game files OpenYR needs and copies missing ones, and installing mods.
- [Settings](SETTINGS.md): where each setting is on the options screens, its key and default, and the settings registry behind it.
- [Keyboard defaults](KEYBINDS.md): the Classic and Modern control schemes and every command's default key.
- [Replays](REPLAYS.md): recording a skirmish or a multiplayer match, the Replays list, watching a replay, using replays on an out-of-sync report, the replay file and the state hashes that prove a replay reached the same result.
- [Colour-blind correction](COLOURBLIND.md): the settings, the matrices, the Daltonize correction and its limits.
- [Testing with the CnCNet client](CNCNET_TESTING.md): the CnCNet page, the copy of the client folder, which lobby options and game modes to use, and what to send after a desync.

## Building and contributing

- [Building OpenYR](BUILDING.md): supported toolchain, commands, outputs, build identity, and continuous integration.
- [Code map](CODE_MAP.md): the folders, the files of each subject, where a frame, an order and a trigger start, and what to change for common jobs.
- [Style](STYLE.md): source formatting, naming, C++ use, and comments.
- [Shared helpers](HELPERS.md): the utilities new code should reuse, grouped by job, with the traps each one has.
- [Unattended test runs](AUTOTEST.md): the `-AUTOTEST=<script>` runner.
- [Audio testing](AUDIO_TESTING.md): the audio log, the muted recording and its check.
- [INI checker](INICHECK.md): reports rules keys the engine does not read and values it cannot read.
- [Automated playtesting](PLAYTEST.md): the agent bridge, which lets a program play a match one step at a time.
- [Interface consistency](UI_CONSISTENCY.md): the sizes, wording and layout rules every menu and dialog follows.
- [Map lister](MAPINFO.md): lists a map's triggers, tags, teams, scripts and starting objects by name, with `--find` and `--json`.
- [OpenYR-only INI keys](OPENYR_KEYS.md): every key we read that gamemd does not, grouped by file, with its default, effect and manual page.

See [CONTRIBUTING.md](../CONTRIBUTING.md) for contribution and review rules.

## Design and reference

- [History](HISTORY.md): source lineage and reconstruction history.
- [Rationale](RATIONALE.md): reconstruction tools, recovered structure, and non-obvious implementation choices.
- [Project direction](DIRECTION.md): long-term architecture.
- [The saved game format](SAVE-FORMAT.md): the layout of a `.SAV` file: its header, listing fields, compressed content, and object records.
- [Network timing](NETCODE.md): how a network game schedules orders, how the timing policy picks its values, how it compares with gamemd, and measured order delays.
- [Multiplayer game modes](MULTIPLAYER_MODES.md): the modes gamemd defines in `MPModesMD.ini`, the virtual slots of its mode class, and what the port applies from them.
- [Lobby game modes](LOBBY_MODES.md): a mod's game modes and game options in the CnCNet client's files, how a choice becomes a match, and the skirmish screen.
- [ts-patches in OpenTS](TS-PATCHES.md): each CnCNet ts-patches patch and what OpenTS does in its place.
- [True-colour sprites](TRUECOLOUR.md): PNG sheets drawn in place of SHP frames, with an optional house-colour mask.
- [Modern interface](INGAME_UI.md): the compact panels over the map, their layout and settings.
- [Glyph support](GLYPHS.md): which scripts each text path can draw.
- [Loading screen pieces](NATIVE_LOADING_UI.md) and [high-resolution loading pictures](LOADSCREEN_HIRES.md).
- [Installer and mod install rework](INSTALLER_REWORK.md): why the installer was reworked, how it works and its checklist.

## Graphics and performance

- [HDR output](HDR.md): the HDR10 back buffer, the composite pass that keeps the SDR colours, its settings and how it falls back to SDR.
- [Emissive mask](EMISSIVE_MASK.md): the mask that tells the HDR composite which pixels are light sources.
- [Graphics device loss](DEVICE_LOSS.md): how the game restarts its renderer when the graphics device is lost, and what the devicelost test step covers.
- [GPU map drawing](GPU_MAP.md), [GPU voxel drawing](GPU_VOXELS.md) and [drawing voxels straight into the scene](GPU_DIRECT_VOXELS.md): the GPU object pass.
- [Drawing everything on the GPU](GPU_DRAW_ALL.md): what the processor still draws, what causes single slow frames, and the planned stages.
- [Render thread](RENDER_THREAD.md): `RenderThread`, which moves Direct3D 11 submission and the present to a thread of its own.
- [Performance timing](PERFORMANCE.md): the timing log, the performance overlay, zoom changes and the path search speed-ups.
- [Performance rework plan](PERF_REWORKS.md): the large reworks ranked by gain for the work.
