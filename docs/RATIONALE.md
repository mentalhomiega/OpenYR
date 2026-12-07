# Rationale

This document explains why the reconstructed source looks the way it does: the
tools used, how the original structure was recovered, and choices that may
otherwise look accidental. It grows as the same questions recur.
[History](HISTORY.md) records the source's origin, and
[Project direction](DIRECTION.md) covers the engine's future.

## Reconstruction tools

The reconstruction used:

- The original compiler, or the closest known match. For MSVC 6 and
  later, the executable's Rich header identifies the build tools.
- An interactive disassembler and decompiler that turns assembly into
  pseudo-C and keeps a persistent database of recovered names and types.
- A tool that builds object files from extracted assembly or directly from the
  binary.
- [objdiff](https://github.com/encounter/objdiff), which compares those
  objects with objects compiled from the reconstructed source.

## Recovering module file names

Most file names survive in the Red Alert and Renegade source releases.
Tiberian Sun through Yuri's Revenge also print many names in debug and error
output. The rest are informed guesses, but they can be made with some
precision. The MSVC IDE sorts project files alphabetically, and the linker
preserves that module order. A module's known neighbors and purpose narrow the
possible names, and inserting a candidate into that order quickly shows
whether it fits.

## Underscore-prefixed file names

The Visual Studio solution groups `code/` files such as `_map.cpp`,
`_rules.cpp`, and `_mixfile.cpp` as init files. They contain globals and
static initializations.

Many globals and static initializations occur at the start of the binary. Red
Alert keeps most of them in `globals.h` and `globals.cpp`; Tiberian Sun split
them across more files. Since the IDE and linker use alphabetical module
order, their position implies names that sort before ordinary source files. A
leading underscore is the likely prefix. Released Red Alert and Renegade
sources confirm this convention, from `_WSPROTO.CPP` beside `WSPROTO.CPP` in
Red Alert to the many underscore-prefixed files in Renegade's `wwlib`.

## Definition headers: the `.hh` files

Red Alert puts nearly all definitions in one `defines.h`. The reconstruction
instead gives each set of definitions its own `.hh` file. These files are
intended for definitions. New `.hh` files should avoid static initialization
and nontrivial inline code.

This keeps the cost of including a type small. A normal class header makes the
compiler process everything else that header contains, even when a file needs
only one enumeration or type. A definition-only header avoids carrying that
work across every file that uses the definition.

Comments in `rules.ini` refer to definition and enumeration files as `.hh`,
which is why the reconstruction uses that extension instead of `.hpp`.

## Recovering dialog, control, and string names

Language-resource names come from Red Alert 2. Its different dialog system
exposes likely dialog and control IDs. Some versions of both games also print
these IDs in debug output.

Red Alert 2 indexes strings by label and stores those labels in its string
table. Cross-referencing that table with Tiberian Sun's string table recovers
the original string defines, except for Firestorm additions absent from Red
Alert 2.

## Assigning code to modules

The original Tiberian Sun code placed static initializations in headers, so
many modules contain duplicate initializations of the same globals. Each new
set marks the start of another module's functions and data, allowing code to be
assigned to modules with high confidence.

## The C runtime's trigonometry is the same on every CPU

Some simulation code still calls the C runtime for sine, cosine, tangent, arctangent, arcsine, exponent, logarithm and power: the rocket, drop pod, bounce, hover, jump jet and bullet code, the building facing and the random map generator. The 64-bit Microsoft runtime picks between two implementations of these at start-up, by whether the CPU has FMA3 instructions, and the two give different results. On the machine we measured, with the chop rounding the game runs in, `sin(1)` differed in its low bits. The simulation truncates these results to integer coordinates and facings, so two players on different CPUs could disagree on where a rocket lands.

`Sim_Math_Init()` in `code/simmath.h` calls `_set_FMA3_enable(0)`, so every machine uses the one implementation. Start-up calls it before anything else runs, and a test program that checks simulation maths calls it too. `tests/simmath` pins the results of fourteen calls as bit patterns and fails on a machine that takes the other path; with the call removed it fails here. Every simulation call now goes through the `Sim_` functions in `code/simmath.h`, which return what the `std::` functions return, so there is one place to change. The `simmathlint` test (`cmake/CheckSimMath.cmake`) fails when a file under `code/` calls the runtime directly. It skips `code/audio/`, `code/bink/`, `code/sdl/`, `code/ui/` and a short list of draw-only files named in the script. The Linux port still needs its own answer, because glibc is a third implementation: the `Sim_` functions have to return results that match the Windows runtime, for example from the `gmmath.h` tables, before a Linux build can play a Windows build.

## Gamemd-exact distances and trigonometry

Simulation code that must match the original executable uses the helpers in
`code/gmmath.h`. They reproduce the square root, sine, cosine, and length
routines of `gamemd.exe` (Yuri's Revenge 1.001) bit for bit. Their tables are
built at first use from integer and IEEE double arithmetic, so every machine
builds the same values.

- The square root table is `floor((sqrt(v) - 1) * 2^23)` for the bucket start
  `v` that a 13-bit mantissa index selects. The result is never above the true
  root, so an integer length can read one less than the exact value: 1000
  along one axis reads 999 and 129 along one axis reads 128.
- The sine table holds the chop of `sin(i * pi / 4096)` for pi as a double.
  Two quarter-turn entries, at 4096 and 8192, are stored as gamemd has them
  because no formula found reproduces them. The table is verified against the
  executable for every entry the game can reach.
- The arccosine (`Gamemd_Acos`) returns pi / 2 minus the table of
  single-precision arcsines at `trunc((x + 1) * 2048)`. The table is built from
  IEEE double arithmetic and matches all 4097 entries of gamemd's table. The
  angle therefore moves in steps of about 1 / 2048 of its argument.
- The arctangent table (`atan2` in gamemd) is generated the way the original
  was. Its argument starts at 0 and each step adds `K`, about 0.0244, with both
  rounded toward zero to single precision. Entry `i` is the single precision
  arctangent of the `i`-th argument, which is why nearest rounding of
  `atan(n * K)` does not match. `Gamemd_Atan2` indexes the table by
  `trunc(y / x / K)`, so angles are quantized in steps of up to `K` near the x
  axis. Facing from coordinates and from velocities uses it, and so do the
  simulation's shrapnel and fire directions, disk laser ring start, base
  placement and defense quadrants, safe-point search, and infantry scatter.

Helpers the simulation switched to them include the integer and single
precision length functions used by distance checks, the ballistic offset,
and the coordinate move. Rendering and tool code keep the standard library,
except that the coordinate `Direction` helper, which some drawing code calls,
uses `Gamemd_Atan2` too.

## Why the binary does not match exactly

The reconstruction was not intended to reproduce the exact 2.03 executable.
Doing so would require its missing DBG or PDB symbols; without them, some of
the necessary information is unrecoverable. The goal was instead to match
every function, its referenced data, and loose data found during analysis.
Some unreferenced data may remain undiscovered.

[History](HISTORY.md#function-level-matching) records the resulting match
statistics. Most data sections also differ, and some functions may never
match. A future Red Alert 2 decompilation may still provide evidence for more
of them.

The remaining mismatches have several causes:

- MSVC of that era is inconsistent, and nearby code can affect its output.
- One missing or extra inline can prevent a function from matching.
- `static` affects code generation even when a `static const` value is
  optimized away. In `Dropship_Screen`, adding the correct values raised the
  match from 65% to 98%. Such constants can often be found as unreferenced
  data in the binary.
- An object file's BSS section is sorted by a hash of each symbol's name, so
  reproducing its order usually requires the original symbol names. When the
  hash is known, equivalent names can be guessed or brute-forced.
- The compiler may swap vtables or change RTTI entry flags unpredictably.
- Include order changes code and data order, especially for inlines, vtables,
  and other compiler-generated data.

Two divergences were deliberate. The duplicate static initializations
described under [Assigning code to modules](#assigning-code-to-modules) were
removed because they made the reconstruction harder to work with. Includes
also follow a fixed sort order, even where that changes a module's original
data order. Exact executable matching was out of scope, so both tradeoffs were
accepted.
