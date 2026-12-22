# Building OpenYR

> [!IMPORTANT]
> OpenYR supports Visual Studio 2022 `x64` builds in Debug and Release. There
> is no 32-bit build: configuration stops with an error for any platform other
> than `x64`. A successful build does not verify runtime behavior.

## Supported target

| Component | Requirement |
| --- | --- |
| Host | Windows |
| Target platform | 64-bit Windows (`x64`) |
| Processor | Any x64 processor |
| Generator and compiler | Visual Studio 2022 MSVC 19.30 or newer |
| Windows SDK | A Visual Studio-installed Windows SDK |
| CMake | 3.23 or newer |
| C++ language level | C++20 |
| Configurations | Debug and Release |

Other generators, compilers, architectures, and configurations are currently
unsupported.

Install Visual Studio 2022 with the **Desktop development with C++** workload,
a Windows SDK, and CMake 3.23 or newer. Git for Windows is needed to clone the
repository and initialize its dependencies, but not to compile a complete
source tree.

### Why the build is 64-bit only

We build the 64-bit game only. The 64-bit build ran 12 to 51% more frames a second in
our measurements ([PERFORMANCE.md](PERFORMANCE.md#build-variants)), and the two builds do not compute the same game,
so they could not share network games or replays. The flight of homing projectiles differs in the last bits of its
double-precision math, which we put down to the two C runtimes' math functions, and the difference grows: on a large
Mental Omega mission the two builds' state hashes were equal to frame 5,555 and different from frame 5,556. On that mission, one frame before the first different hash the saved state of nine projectiles already differs in the last bits of their velocity, and the first different event is where a missile leaves its smoke. A homing projectile steers with double-precision math through the C runtime (`std::sin` in `BulletClass`, and the angle and length functions of its velocity); we have not narrowed the difference to one function.

What this means for a player who comes from a 32-bit build:

- Network games. A 32-bit build cannot join a game of the 64-bit build in the built-in CnCNet lobby, in a LAN
  game or in a match started from a launch file (`SPAWN.INI`, as the CnCNet client starts one). The build id that the
  CnCNet room announces names the platform. The build number that LAN games and launch-file matches compare carries
  it in its top byte: `1` for `x64`, and `0` for a 32-bit build and for every build made before the number carried the
  platform. A launch-file match still starts beside a player whose build sends no build number at all, as builds
  before Beta 34 do; the log names that player as unknown.
- Replays. A replay records the platform that wrote it and plays only on that platform.
- Saves. A save made by a 32-bit build of the same save revision loads in the 64-bit build. A save holds each pointer as a four-byte
  identity ([SAVE-FORMAT.md](SAVE-FORMAT.md)), and in our checks each build loaded the other's save of a stock
  skirmish and of a large Mental Omega mission and played on with the same state hashes as the game that was saved.

We play the Bink movies with our own decoder (`code/bink/`, ported from FFmpeg), so the game does not need
the player's `BINKW32.DLL`, which is a 32-bit library that a 64-bit process could not load.

The game thread rounds floating-point results toward zero for the whole run, as gamemd does. The 64-bit build does
all its floating-point work in SSE registers and sets their rounding mode (MXCSR) at startup; the debug log's
`Rounding mode at frame 0` line shows `(toward zero)`.

## Dependencies

The renderer uses [bgfx](https://github.com/bkaradzic/bgfx), vendored through
`thirdparty/bgfx.cmake` at a tested tag. That submodule contains bgfx, bx, and
bimg as nested submodules, so initialize it recursively:

```powershell
git submodule update --init --recursive
```

The audio layer uses [miniaudio](https://github.com/mackron/miniaudio),
vendored through `thirdparty/miniaudio` at a tested tag and compiled as one
translation unit from `thirdparty/miniaudio-impl.c`.

The user interface toolkits are [RmlUi](https://github.com/mikke89/RmlUi),
with [FreeType](https://freetype.org) rasterizing its fonts, and
[Dear ImGui](https://github.com/ocornut/imgui) for developer overlays. They are
vendored through `thirdparty/RmlUi`, `thirdparty/freetype`, and
`thirdparty/imgui` at tested tags. FreeType builds with its bundled zlib copy
and without bzip2, PNG, HarfBuzz, or Brotli; Dear ImGui is compiled from its
core sources without any of its bundled backends.

[SDL](https://github.com/libsdl-org/SDL) 3 is vendored through `thirdparty/SDL`
at a tested tag and linked statically. Only its video subsystem, which covers
the window, its events, and keyboard and mouse input, is built. Its audio,
rendering, GPU, camera, joystick, haptic, HIDAPI, sensor, power, dialog, and
tray subsystems are left out, along with its OpenGL, OpenGL ES, and Vulkan
support.

For a fresh clone, use `git clone --recurse-submodules`. Configuration stops
with instructions if a submodule is missing. Update a pinned tag in a
separate change.

Compression uses [LZO](https://www.oberhumer.com/opensource/lzo/) 2.10,
vendored under `thirdparty/lzo` and built by `thirdparty/CMakeLists.txt`.
Upstream publishes releases as a tarball rather than through a repository, so
this copy is checked in instead of pinned as a submodule. It holds only the
LZO1X-1 sources the engine calls; take a later release by extracting it over
the files already there, in a separate change.

## Configure and build

Run these commands from the repository root in PowerShell:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
cmake --build build --config Release
```

`-A x64` is required. Configuration stops with an error for `-A Win32`, and for
a build directory that was configured for `Win32` before. To turn such a
directory into an `x64` one, delete it, or everything in it, and configure it
again with `-A x64`. CMake cannot change the platform of an existing directory,
and the 32-bit object files in it must not be linked into the 64-bit game:

```powershell
Remove-Item -Recurse -Force build
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
```

CMake normally finds Visual Studio through the Visual Studio Installer. For an
unregistered installation, set `CMAKE_GENERATOR_INSTANCE` to its directory and
product version.

The solution contains only Debug and Release. Each writes its runtime files to
`<build directory>/bin/<configuration>/` and copies nothing anywhere else. The
test harnesses build into `<build directory>/test-bin/<configuration>/`, so
`bin/` holds only what the game runs. Compiler and linker intermediates stay in
the selected build directory.

The `sdlwindow` test is registered only when the build is configured with
`-DOPENTS_DESKTOP_TESTS=ON`, which continuous integration sets. The test raises
its own window, sets the keyboard state, and moves the pointer into the window,
so run it on a desktop nobody is using. It fails while another window, such as
a running game, keeps the keyboard focus. Checks that need the pointer over the
window are reported as not run when the pointer cannot be moved there.

| Configuration | Runtime files |
| --- | --- |
| Debug | `OpenYRGameD.exe`, `OpenYRGameD.pdb`, `OpenYRGameD.map`, `Language.dll`, `ui/` |
| Release | `OpenYRGame.exe`, `OpenYRGame.pdb`, `OpenYRGame.map`, `Language.dll`, `ui/` |

`ui/` is the repository's directory of UI documents, styles, and font. The
`OpenTSUIFiles` target places it beside the executable, so an edited document
reaches the output without a relink.

Run a build from its output directory, naming the game data with `-DATADIR=`:

```powershell
build\bin\Debug\OpenYRGameD.exe -DATADIR=Run
```

`OPENTS_GAME_DIR` names that data directory for the generated Visual Studio
debugger settings and defaults to `Run/`. The data directory is only read from.
Saved games, logs, and crash reports go to the user directory, which defaults to
the executable's own directory, so a build writes beside itself unless
`-USERDIR=` says otherwise.

## Packaging a play build

`scripts/package_modern.ps1` in the workspace and `scripts/package_gedo_mp.ps1` package a build that already exists.
Both package
`build-<Build>\bin\Release`, where `<Build>` is the `-Build` name, `modern` by default; `-BinDir <folder>` packages
another build output folder instead. The scripts read the platform of `OpenYRGame.exe`, `Language.dll` and, for the setup
package, `OpenYR.exe` and `OpenYR-Setup.exe` from each file's header and stop without writing a package when one is
not 64-bit, such as a file left from a 32-bit build. Build the `OpenTS`, `Language`, `OpenYRSetup` and
`OpenYRLauncher` targets in the same build directory. The package needs 64-bit Windows.

`scripts/package_linux.py <zip> [output folder]` makes `OpenYR-<version>-linux.tar.gz` and its `.sha256` from the finished
zip, for the players of [LINUX.md](LINUX.md). The programs are the zip's, unchanged. It leaves out the batch files, the
zip's `README.txt` and the `user` folder, and adds `scripts/linux/openyr.sh` and `docs/LINUX.md`. Two tests need no game files:
`python scripts/test_package_linux.py`, and on Linux `sh scripts/linux/test_openyr.sh`, which runs `openyr.sh` against
made-up Steam folders and stand-ins for Proton, `umu-run` and Wine.

## Whole-program and profile-guided builds

Two CMake options change how the Release game is optimised. Both are off by default, and a build without them
compiles and links with the same flags as before. They need the MSVC compiler and apply to `OpenYRGame.exe` and the
static libraries it links; Debug builds, the tests and the tools are unchanged. Use a build directory of its own,
since every object file is compiled differently.

| Option | Effect on the Release game |
| --- | --- |
| `-DOPENTS_LTO=ON` | Compiles with `/GL` and links with `/LTCG`, so the linker generates the code and inlines across source files |
| `-DOPENTS_PGO=INSTRUMENT` | As `OPENTS_LTO`, and links a game that counts how it runs (`/GENPROFILE`) |
| `-DOPENTS_PGO=OPTIMIZE` | As `OPENTS_LTO`, and links with the counts in the profile database (`/USEPROFILE`) |
| `-DOPENTS_PGO_DATA=<file>` | The profile database. The default is `<build directory>/bin/Release/OpenYRGame.pgd`, beside the game |

The floating-point flag (`/fp:precise`) is the same in all of them.

A link-time optimised build:

```powershell
cmake -S . -B build/lto -G "Visual Studio 17 2022" -A x64 -DOPENTS_LTO=ON
cmake --build build/lto --config Release --target OpenTS
```

A profile-guided build takes two links of the same objects with a training run between them:

```powershell
cmake -S . -B build/pgo -G "Visual Studio 17 2022" -A x64 -DOPENTS_PGO=INSTRUMENT
cmake --build build/pgo --config Release --target OpenTS
# Play the training scenes with build\pgo\bin\Release\OpenYRGame.exe and let each game exit normally.
cmake build/pgo -DOPENTS_PGO=OPTIMIZE
cmake --build build/pgo --config Release --target OpenTS
```

`scripts/pgo_build.ps1 -Build <name>` runs all four steps on `build-<name>` in the workspace that holds the worktree:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/pgo_build.ps1 -Build agent50
```

The script builds the instrumented game, plays six training scenes hidden through the workspace's `scripts/run_autotest.ps1`, merges the `.pgc` files into `OpenYRGame.pgd` with `pgomgr`, deletes them, and links the optimised game. `-Stage instrument`, `train` or `optimize` runs one step, and `-Scenes` limits the training to the named scenes. A scene that leaves no `.pgc` file stops the script. The scenes are:

| Scene | Script | What it plays |
| --- | --- | --- |
| `etotal` | `tests/pgo/etotal.txt` | Mental Omega Epsilon 22 "Unthinkable" (ETOTAL), 3,000 frames, 3840x2160, furthest zoom |
| `gedo` | `tests/pgo/gedo.txt` | Gedo Edition co-op map `coop_paradox`, 2,500 frames, 3840x2160, furthest zoom |
| `campaign-all02` | `tests/pgo/campaign-all02.txt` | Allied 2 (`ALL02UMD`) with 240 placed units sent against the Yuri bases, 4,200 frames |
| `campaign-sov05` | `tests/pgo/campaign-sov05.txt` | Soviet 5 (`SOV05UMD`) with no input, 3,000 frames |
| `mo-skirmish` | `tests/pgo/mo-skirmish.txt` | Mental Omega skirmish on `XMP08T2` against three computer players, 4,000 frames |
| `menus` | `tests/autotest/menu-layout-fit.txt` | The title menu and every Settings page |

The scenes need the Mental Omega and Gedo Edition mods in the game folder. The training takes about 25 minutes. The profile data stays in the build directory: `bin/Release/OpenYRGame.pgd`, plus a copy of it and `training.txt` (the scenes and the commit) in `pgo-profile`. `*.pgd` and `*.pgc` are ignored by git.

The optimised game plays the same game as the plain build. `/fp:precise`, the `_controlfp_s` round-toward-zero call and `Sim_Math_Init()` (`_set_FMA3_enable(0)`) are unchanged, and `/LTCG` keeps the calls in `WinMain` in that order. The disassembly of the optimised and the plain `OpenYRGame.exe` holds the same 438 FMA instructions, all in runtime and library code. The profile changes which functions are compiled for speed (22% of them in the first profile) and how they are laid out, not what floating-point operations they use. Check a new profile the same way: run the regress against `expected-dev` and a network game between the optimised and the plain `OpenYRGame.exe`.

A release package would use the optimised folder in place of the plain one: run `scripts/pgo_build.ps1` on the build directory, then `scripts/package_modern.ps1 -Build <name>` as before, since the packager reads `OpenYRGame.exe` from `build-<name>\bin\Release`. The packager runs no PGO step yet, and the release packages are still plain builds.

The instrumented game runs several times slower than a Release build and loads `pgort140.dll`, which the build
copies beside it from the compiler's folder. Each game that exits normally writes one `OpenYRGame!<n>.pgc` file into
the folder it ran in; a game that is killed writes none. The `OPTIMIZE` link merges every `.pgc` file that is
beside the profile database into it. A game run from the build's output directory writes them there; move the
files of a copy that ran elsewhere beside the database first. Delete `OpenYRGame.pgd` and the `.pgc` files before a
new `INSTRUMENT` build to start from an empty profile. The `OPTIMIZE` configuration stops with an error when the
database does not exist.

The instrumented game takes several seconds to write its counts when it exits, so the hang watchdog can log a
report at that point. The report does not affect the profile.

The profile describes the objects it was recorded with. After a source change, repeat all three steps.

The profile decides what the build is fast at, so record it on the scenes that matter and keep the list with the
build. [PERFORMANCE.md](PERFORMANCE.md#build-variants) gives the training scenes we used and what each variant
measured. The release packages are plain Release builds.

## The setup program

The `OpenYRSetup` target builds `OpenYR-Setup.exe` into `<build directory>/bin/<configuration>/`, beside `OpenYRGame.exe`. Its logic is in `tools/setup/`, and the `setup` ctest drives that logic against temporary folders only.

The executable carries no game data. `scripts/package_modern.ps1 -Build <name>` builds a package from `build-<name>` and `src-<name>`. It appends the package's files, stored without compression, and a 24-byte trailer to a copy of the executable, and writes `build/packages/OpenYR-<version>-Setup.exe`. The zip the script already wrote stays as the fallback. The script stops when `OpenYR-Setup.exe` has not been built in that build directory.

The `OpenYRLauncher` target builds `OpenYR.exe`, the launcher that starts the game and offers beta updates. The setup installs it beside `OpenYRGame.exe`. See [The launcher and beta updates](LAUNCHER.md).

Without switches the setup shows a wizard. These switches run it silently:

| Switch | Effect |
| --- | --- |
| `/S` | No window. The exit code is 0 on success, 1 on failure, 2 when the OpenYR folder cannot be used, and 4 when no Yuri's Revenge install was found or the one given is not one. The wizard exits with 3 when it is cancelled. |
| `/YR=<folder>` | The Yuri's Revenge folder. Without it, the first install found is used. |
| `/DIR=<folder>` | The OpenYR folder. The default is `C:\Games\OpenYR` (`<system drive>\Games\OpenYR`), or an existing install under `%LOCALAPPDATA%\Programs\OpenYR`. |
| `/DESKTOP=0` | No desktop shortcut. The default is to make one. |
| `/DESKTOP=keep` | Refresh the desktop shortcut only when this install already has one. The launcher's update uses it. |
| `/NOSHORTCUTS` | Write no Start Menu, desktop or Apps & Features entry. The tests use it. |
| `/RUN` | Start OpenYR when a silent install ends. |
| `/UNINSTALL` | Remove OpenYR from `/DIR`, or from the folder the setup runs in. |
| `/DELETEDATA` | With `/UNINSTALL`, also delete the settings, saves and Debug log. |
| `/LOG=<file>` | Append what the run did to a file. |
| `/SHOTDIR=<folder>` | Save a PNG of each wizard page, walking the pages by itself. The window is not shown on screen and never takes the focus, no shortcut or registry entry is written, nothing is installed or removed for the uninstall pages, and a message that would open a box is logged and ends the run with exit code 5 (6 when the install folder cannot be used). |
| `/PAYLOAD=<folder>` | Install from a package folder instead of the one inside the executable. |

With `/S` or `/SHOTDIR` the setup refuses an argument it does not know, writes it to the log and exits with 2, so a switch that a shell rewrote cannot be ignored. Git Bash rewrites `/NOSHORTCUTS` into a path; run the setup from PowerShell or set `MSYS_NO_PATHCONV=1`.

An install writes to the OpenYR folder, the player's Start Menu and desktop, and the Apps & Features key. It writes nothing to the Yuri's Revenge folder and needs no administrator rights.

| File or folder | Contents |
| --- | --- |
| `OpenYR.exe`, `OpenYRGame.exe`, `Language.dll`, `ui\`, `licenses\`, `LICENSE.md`, `TESTERS.md`, `CnCNet setup.bat` | The program files. The launcher is `OpenYR.exe`. The Play scripts and `README.txt` are not installed; the zip carries them. |
| `OPENTS.INI` | `[Paths] DataDirectory=` names the Yuri's Revenge folder and `UserDirectory=user` names the folder for the player's files, so the game reads its data from there and keeps its own files in `user\`. Each install and update rewrites only those two keys; other lines, such as `[Update]`, are kept. |
| `openyr-install.ini` | The build, the commit, the Yuri's Revenge folder and the program files written. Updates and uninstall read it. |
| `Uninstall OpenYR.exe` | A copy of the setup without its package. |
| `user\` | `RA2MD.INI` and `SPAWN.INI`, copied only when missing. The game's settings, saves and screenshots also go here. |

The shortcuts are `OpenYR.lnk` on the desktop, when asked for, and `OpenYR.lnk` and `Uninstall OpenYR.lnk` in `Start Menu\Programs\OpenYR`. The `OpenYR.lnk` files start `OpenYR.exe`. A package without the launcher starts `OpenYRGame.exe` instead. The Apps & Features entry is `HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\OpenYR`.

An install over an existing one replaces the program files, removes the program files the earlier build wrote that the new one does not ship, and leaves `user\` as it is. Uninstall removes what `openyr-install.ini` lists, the shortcuts and the registry entry. `user\` and `Debug\` stay unless `/DELETEDATA` is given.

The setup writes a package entry only when its name is relative and has no drive or stream colon, wildcard, control character, empty step, `..` step, step ending in a dot or a space, or device name such as `CON` or `NUL`. It skips any other entry. It deletes a line of the `[Files]` list in `openyr-install.ini` only when the line passes the same test unchanged and does not name `user\`, `Debug\`, `OPENTS.INI` or the record itself, and it logs each line it ignores. It writes and deletes nothing through a junction or symbolic link inside the install folder: an install stops with an error, and an uninstall leaves the file and reports it. The self-removal of the uninstaller is skipped when the install path holds a `%` or a quote, since `cmd.exe` would read it differently. Both programs load DLLs from System32 only, set by `SetDefaultDllDirectories` at start and by `/DEPENDENTLOADFLAG:0x800` in the link line.

The `setup` ctest covers the find, install, update and uninstall logic with a fake Yuri's Revenge folder and a fake package, and checks that the Yuri's Revenge folder is unchanged. It also covers the name rules, a damaged record and, where the system allows a link to be made, a link inside the install folder. Whether the installed copy finds the game's data needs the game, so check it with `scripts/run_autotest.ps1 -InstallDir <folder>`.

## Experimental clang-cl cross-build

An unsupported Linux cross-build is available for compiler-portability work. It
uses native `clang-cl`, LLD, and LLVM library and resource tools with the
MSVC headers and libraries. It does not expand the supported build matrix or
establish runtime behavior.

The reconstructed codebase may still contain undefined behavior that the
supported MSVC build happens not to expose. A successful clang-cl build may
therefore run incorrectly or fail at runtime; validate any result separately.

Provide a directory containing a Visual Studio layout and Windows SDK. The
cross-build uses the layout's default MSVC toolset and newest complete SDK.
Configure a single-configuration Ninja build:

```bash
cmake -S . -B build/clang-cl -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-cl-msvc.cmake \
  -DOPENTS_MSVC_ROOT=/path/to/msvc
cmake --build build/clang-cl
```

The toolchain requires `clang-cl`, `lld-link`, `llvm-lib`, `llvm-mt`, and
`llvm-rc` on `PATH`. It exports `compile_commands.json`; one configuration in
`.vscode/c_cpp_properties.clang.example.json` reads that file for IntelliSense.

## Build from Visual Studio Code

With the recommended extensions installed, the repository provides:

- CMake Tools settings;
- a configure task, a configuration picker, and hidden per-configuration tasks
  used by the launch configurations;
- launch and attach configurations;
- Test Explorer integration.

Standard VS Code shortcuts such as `Ctrl+Shift+B`, `F5`, and `Ctrl+F5` work as
usual.

## Build identity

The top-level `CMakeLists.txt` declares the project version in
`project(OpenTS VERSION ...)`. Since `project()` accepts only numbers, any
SemVer prerelease label goes in `OPENTS_VERSION_PRERELEASE`. Both values must
match the development entry in the manual's release registry;
`python manual/tools/manage.py check` verifies this.

Each build writes two generated headers from that version and the repository
state:

| Header | Contents |
| --- | --- |
| `opents_version.h` | The version components, the version string, a prerelease flag, and the packed version number |
| `opents_build.h` | The commit, branch, commit date, whether tracked files were modified, and the version as it is displayed |

The packed version stores the major, minor, and patch components in one byte
each. Saves and network peers reject a different number. Builds within one
release cycle, including prereleases, share it, but their saves, replays, and
network sessions may still be incompatible. The save stamp does not record the
target platform, so a 32-bit save still loads. The build number that LAN games
and launch-file matches compare adds the platform in its top byte; see
[Why the build is 64-bit only](#why-the-build-is-64-bit-only).

The version resources in `OpenYRGame.exe` and `Language.dll`, the title screen,
version dialog, crash report, and debug log banner all read these headers. A
normal build shows the version and commit, such as `0.1.0 (ab12cd3)`, plus a
marker when tracked files are modified. The commit identifies the build for
diagnostics; it is not a save or network compatibility stamp. An official
build configured with `-DOPENTS_OFFICIAL_BUILD=ON` shows only its declared
version.

A build configured with `-DOPENTS_NIGHTLY=ON` also shows a nightly number and
the local time of its commit, such as `0.2.0 Nightly 3 after Beta 32,
2026-11-01 17:34 (ab12cd3, x64)`. The number counts first-parent commits since
the newest `beta*` tag that the commit contains, so each merge into the
integration branch raises it by one. Without such a tag, the build shows the
normal version and commit. `-DOPENTS_OFFICIAL_BUILD=ON` takes precedence.

`opents_version.h` changes only with the version, so an ordinary commit does not
rebuild code that reads only that header. `opents_build.h` is checked on every
build, so a new commit appears without reconfiguring; an unchanged header is
not rewritten.

A tag or pull-request build uses a detached checkout with no branch. Its stamp
uses a ref that points to the commit, preferring a tag, so a pull-request CI
build names the pull request instead of `HEAD`.

Git is optional at build time once the complete source tree is present. Without
Git or repository metadata, the build records the commit as `unknown` and shows
the version without one.

## Memory-checked build (AddressSanitizer)

A build with the MSVC AddressSanitizer reports a read or write past an object, a use after free and a double free at the first bad access, with the stacks that allocated and freed the memory. We use it to find the faults that otherwise show up as a crash somewhere else, hours later. It needs the 64-bit build and Release, and it takes its own build folder, so it never mixes with the normal one:

```powershell
cmake -S . -B build-asan -G "Visual Studio 17 2022" -A x64 -DOPENTS_ASAN=ON
cmake --build build-asan --config Release --parallel 2
```

`OPENTS_ASAN=ON` compiles every file of the tree, the third-party libraries included, with `/fsanitize=address /Oy- /Zi`, links with `/DEBUG /INCREMENTAL:NO`, and removes `NDEBUG` from the game so that its asserts (for example the index check of `VectorClass`) run. It cannot be combined with `OPENTS_LTO` or `OPENTS_PGO`, and Debug configurations are left as they are.

Expect the game to run at about half speed and to use about twice the memory. The configure step copies the sanitizer's runtime DLL (`clang_rt.asan_dynamic-x86_64.dll`) beside the game, the launcher and the tests, so they start without the compiler's folder on the path. The unit tests run as usual (`ctest --test-dir build-asan -C Release`), except that `launcher_e2e` is left out, because it copies the launcher to other folders. To play an autotest, copy the build's `bin\Release` to a folder, put the runtime DLL in it with an `OPENTS.INI`, and run the script with `scripts/run_autotest.ps1 -InstallDir`, as the regression suite does. Set `ASAN_OPTIONS=log_path=/folder/name` first, with no drive letter (a colon ends the option): the game has no console, and the report would otherwise be lost. A report ends the game; we treat it like a crash. Leak reports are not available on Windows. A run takes about three times as long, and the watchdog may write a few `exception-hang` folders for frames that took over 5 seconds; they are not hangs. An assert that fails in this build opens a message box and stops the game until the watchdog's report names it (the stack in `stall.txt` shows the assert).

## Fuzz tests

`tests/fuzz` holds one CTest test, named `fuzz_<parser>`, for each parser that reads data from outside the game:

| Test | Parser |
| --- | --- |
| `fuzz_ini` | The INI reader, including the Base64 blocks of a section |
| `fuzz_spawn` | The `SPAWN.INI` reader |
| `fuzz_lcw` | The Format80 decoder, and `OverlayPack` and `OverlayDataPack` read through it |
| `fuzz_lzo` | The LZO block decoder, and `IsoMapPack5` and `PreviewPack` read through it |
| `fuzz_net` | The lobby's game options text, packet header, file offer and file chunk checks |
| `fuzz_csf` | The CSF string table |
| `fuzz_mix` | The MIX archive header and directory |
| `fuzz_image` | The interface's SHP, PCX and PAL decoders |
| `fuzz_pcx` | The engine's PCX reader |
| `fuzz_voxel` | The VXL and HVA readers |

Each test writes its own seed inputs, mutates them with a generator that starts from a fixed seed, and runs a fixed number of mutated inputs through the parser. It needs no game files, and every run gives the same result. A test fails when the parser crashes, runs for more than 10 seconds on one input, asks for a single allocation of more than 256 MiB, throws, or breaks a check on its result. The failure prints the input in hex on the standard error stream.

To reproduce a failure, pass the input to the test with `--file <path>`. `--iterations N` and `--seed S` change the run, as do the `FUZZ_ITERATIONS` and `FUZZ_SEED` environment variables, and `--dump-iteration N` prints mutated input number N. An input that once crashed a parser stays in that test's regression list and runs unmutated before the others.

The Visual Studio build compiles these tests with the rest of `tests/`. On Linux, where the project does not configure, `tests/fuzz` configures on its own. It compiles the engine sources with clang against stand-in Windows headers in `tests/fuzz/shim` and builds with AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
cmake -S tests/fuzz -B build-fuzz -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang
cmake --build build-fuzz -j 2
ctest --test-dir build-fuzz
```

The standalone build links with the system C++ compiler, so it works where only GCC's sanitizer libraries are installed. It is not a supported target and shows nothing about Windows behavior. The SHA and big-number code assumes a 32-bit `long`, so `fuzz_mix` leaves the archive digest check and the header key off.

## Continuous integration

The `Engine` workflow runs for ready pull requests and for pushes to `main`, `yr` and `cloud/**` branches when
their changed paths match its engine and build filters. Draft pull requests do
not build until marked ready; the workflow then builds their current commit.

`Engine nightly` runs daily. A scheduled run cancels itself when the newest
commit is at least 25 hours old; manually started runs always build. This keeps
the latest successful scheduled run attached to downloadable artifacts.

Both use the reusable `Engine build` workflow. It runs one job per platform and
configuration, `x64` Debug and Release by default, each on its own Windows
runner with Visual Studio 2022. A job configures and builds its platform with the commands above,
runs CTest, and uploads the executable, language library, symbol file, `ui/`
directory, and license notices. Artifact names contain the platform,
configuration, and short commit, as in `opents-x64-Release-ab12cd3`. Linker maps
are omitted because the symbol files are sufficient. A failure in any job fails
the workflow.
After a successful pull-request build, `Engine build comment` maintains one
pull-request comment with direct nightly.link downloads.

Publishing a GitHub release runs `Engine release`. It builds the release commit
for `x64` with `-DOPENTS_OFFICIAL_BUILD=ON`, and packages its
`OpenYRGame.exe`, `Language.dll`, `OpenYRGame.pdb`, `ui/`, and the project and third-party
license notices in a zip named after the release tag and the platform, such as
`OpenTS-v0.2.0-x64.zip`. It attaches the zip to the release, and appends notes
generated from the manual's change records by
`python manual/tools/manage.py release-notes`. See
[Maintaining](../manual/MAINTAINING.md) for the full release procedure.

CI collects the uploaded artifacts from `build/bin/<configuration>/`.

## Verification boundary

The supported matrix was last verified with a fresh x64 Release build with
Visual Studio 2026 (MSVC 19.51), which passed all 143 CTest tests. The builds
retain inherited MSVC warnings; warnings are not treated as errors, but contributions
should not add new warnings.

This verifies only that the supported toolchain compiles, links, passes the
tests, and produces the listed files. Runtime behavior requires separate play
testing.

The repository contains no maps, movies, audio, or other original game assets.
Keep legally obtained runtime data local and outside version control. The
repository safety rules are in [CONTRIBUTING.md](../CONTRIBUTING.md).
