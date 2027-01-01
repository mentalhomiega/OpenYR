---
format_id: ini-syntax
title: INI syntax
summary: Defines the section, key, value, and comment syntax accepted by the OpenYR INI parser.
kind: syntax
applies_to:
  - OpenYR INI files
source_files:
  - code/ini.cpp
  - code/ccini.cpp
---

A section begins with `[`, ends at the first `]`, and is named by the text between them. An assignment uses the first `=` to separate its key from its value. Whitespace around the key and around the value is removed.

```ini title="example.ini"
[General]
Name=Example ; text after the semicolon is a comment
```

Section and key names are case-sensitive: `[GAPOWR]` and `[gapowr]` are different sections, and `Strength=` does not set `strength`.

A semicolon starts a comment that runs to the end of the line, wherever it appears, so a value cannot contain one.

These lines are ignored:

- lines before the first section;
- lines without `=`;
- assignments with an empty key or an empty value.

An empty value therefore cannot clear a value that an earlier file set.

Text is UTF-8, and a byte order mark at the start of a file is ignored. A line that is not valid UTF-8 is read as Windows-1252, so a file written in that code page keeps its accented characters. When the game saves an INI file, it writes UTF-8 without a byte order mark.

A line may be any length. When a setting stores its value in fixed-size storage, the value is cut to fit, and the debug log records the cut once per key.

## Repeats and later files

A repeated section header continues the section already read, and a repeated key replaces the value read earlier. The same happens when a file is loaded on top of an earlier one. A section the earlier file lacks is added, and an existing section gains or replaces keys. A map file's rules, for example, are loaded on top of the rules files.

A replaced key moves to the end of its section. This changes its position in a section read in order, such as a type list.

A repeat within one file is written to the debug log with the file, section and key. The log does not show a value that a later file replaces, so check the later files to find which one set a value.

## Adding to a list

A line `+= value` adds the value to the end of its section, as in Ares, so a file can add types to a list such as `[VehicleTypes]` without knowing the keys the list already uses:

```ini
[VehicleTypes]
+=MYTANK
+=MYWALKER
```

Each such line gets a key of its own, `+1`, `+2` and so on, so it never replaces another entry and is not reported as a repeat. The entries keep the order they are read in, and a later file's `+=` lines come after the earlier ones.

## Including other files

A section named `[#include]` lists files to read after the file that holds it, as in Ares. Each entry's value is a file name, and the key is ignored:

```ini
[#include]
1=weapons.ini
2=units.ini
```

The listed files are read in order, each over what the earlier ones wrote, and a listed file may have its own `[#include]` section. A name is looked for as the game looks for any data file, loose in the search folders or in a mounted archive. A name with a drive, a server, a leading slash or a `..` part is passed over, since it leads out of the game's folders. A file that is not found is written to the debug log and passed over, and a file that is already being read, such as the one that includes it, is not read again. The section itself is not stored, and the included files are read after the whole of the including file, wherever the section stands in it.

This applies to every INI file the game reads after startup begins, such as the rules, art, AI and map files.

With the launch option `-Include` the files are listed in a section named `[$Include]` instead, as in Phobos, and `[#include]` is an ordinary section. Each file is then read once, however many files name it.

## Inheriting from other sections

With the launch option `-Inheritance`, as in Phobos, an entry named `$Inherits` lists sections of the same file, with commas between them. An entry that the section lacks is looked for in them, from the first to the last, each with the sections it inherits from itself.

```ini
[BaseTank]
Strength=300
Speed=6

[HeavyTank]
$Inherits=BaseTank
Strength=500 ; and Speed is 6
```

## Malformed values

What happens to a value the game cannot read depends on the kind of value its key expects.

| Kind of value | How it is read | When it cannot be read |
| --- | --- | --- |
| Yes or no | By its first character, in either case. `Y`, `T` or `1` means yes; `N`, `F` or `0` means no. `On` is not recognized. | The setting keeps its default. |
| Whole number | From its leading digits, so `12abc` reads as `12`. A value that starts with `$` or ends in `h`, in either case, is read as hexadecimal instead, so `$10` and `10h` both read as `16`. | The value reads as `0`. A value read as hexadecimal keeps the default when no hexadecimal digit starts the number, as in `$G` or `high`. |
| Decimal number | From the start of the value, so `1.5x` reads as `1.5`. A percent sign anywhere in the value divides the number by 100, so `50%` reads as `0.5`. | The setting keeps its default. |
| Point, offset, vector, color or rectangle | As two, three or four comma-separated numbers, as the key requires. Spaces around the commas are allowed, and anything after the last number is ignored. | The setting keeps its default; no part of the value is kept. |

A decimal number cannot be read when the value does not start with a number. A group of numbers cannot be read when it has fewer numbers than the key requires, or something other than a number where one is expected. For these two kinds, the debug log records the file, section, key and value.

An omitted key is not malformed: it reads as its default.
