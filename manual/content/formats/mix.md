---
format_id: mix
title: MIX archives
summary: Stores named game files in CRC-indexed archive members.
kind: binary
extensions:
  - .MIX
role: archive
source_files:
  - code/mixfile.h
  - code/mixfile.cpp
  - code/ccfile.cpp
  - code/init.cpp
---

Once the game mounts a MIX archive, each of its members opens by name like a file on disk. A loose file with the same name takes precedence over the member, so a loose file can override archive content. The exception is a file the game reads only from cached archives, which [Caching](#caching) lists. Archive members are read-only; a file opened for writing is always a file on disk.

## Mounting and search order

The game searches archives in the order it mounted them. The first archive that holds a member of the requested name supplies it, so an archive mounted earlier overrides that name in every archive mounted after it. Names are matched without regard to case.

Startup mounts these archives in this order:

| Order | Archive | Required | Cached |
| --- | --- | --- | --- |
| 1 | `LANGMD.MIX`, then `LANGUAGE.MIX` | No | No |
| 2 | `PATCH.MIX` | No | No |
| 3 | `PCACHE.MIX` | No | Yes |
| 4 | `EXPANDMD99.MIX` down to `EXPANDMD00.MIX`, or the prefixes a [mod names](/formats/mod-ini/#replacing-base-files-and-archives) | No | No |
| 5 | `ECACHE99.MIX` down to `ECACHE00.MIX`, or the prefixes a mod names | No | Yes |
| 6 | `RA2MD.MIX`, then `RA2.MIX` | No | No |
| 7 | `CACHEMD.MIX`, then `CACHE.MIX` | Yes | Yes |
| 8 | `LOCALMD.MIX`, then `LOCAL.MIX` | No | No |
| 9 | `CONQMD.MIX` | Yes | Yes |
| 10 | `GENERMD.MIX`, then `GENERIC.MIX` | No | Yes |
| 11 | `ISOGENMD.MIX`, then `ISOGEN.MIX` | No | No |
| 12 | `CONQUER.MIX` | Yes | Yes |
| 13 | `CAMEOMD.MIX`, then `CAMEO.MIX` | Yes | Yes |
| 14 | Every `MAPSMD*.MIX`, then every other `MAPS*.MIX`, each group in alphabetical order | No | No |
| 15 | `MULTIMD.MIX` | No | No |
| 16 | `THEMEMD.MIX`, then `THEME.MIX` | No | No |
| 17 | Every `MOVMD*.MIX`, then every `MOVIES*.MIX`, each group in alphabetical order | No | No |
| 18 | `AUDIOMD.MIX`, or `AUDIO.MIX` where it is missing | No | No |

Several of these are normally members of an earlier archive rather than loose files: `CONQMD.MIX`, `GENERMD.MIX` and `ISOGENMD.MIX` are in `RA2MD.MIX`, `CONQUER.MIX` is in `RA2.MIX`, and the cameo archives are in the language archives.

`PATCH.MIX` and the `EXPANDMD` archives are mounted only as loose files, never as members of another archive. While a mod is active, rows 2 to 5 are mounted before row 1, so the mod's archives are searched ahead of the language archives.

If a required archive is missing or cannot be cached, the game stops during startup. An optional archive that is missing is skipped, and later lookups do not search it. A deployment can therefore keep the maps and the multiplayer content loose or in other archives.

A music track or movie whose file is not found in any archive or folder is skipped.

The game also mounts [map packs](/formats/map-packs/) when it builds the multiplayer map list.

### Theater, side and speech archives

Archives mounted after startup are searched after every startup archive.

When a scenario or saved game uses a different theater from the one last loaded, the game drops the previous theater's archives and mounts the new theater's. These are `<Root>MD.MIX` where that file exists, `<Root>.MIX` and `<Suffix>.MIX`, all cached, then `ISO<Suffix>MD.MIX` and `<IsoRoot>.MIX`, not cached. Of the stock theaters only SNOW has a `<Root>MD.MIX`, `SNOWMD.MIX`. [`Root`](/keys/root/), [`Suffix`](/keys/suffix/#scope-theater) and [`IsoRoot`](/keys/isoroot/) are set per theater.

Each time a scenario or saved game loads, the game drops the previous side's archives and mounts those of the player's side. The two-digit side number `<nn>` is the side's position in the side list: `01` for the first side, `02` for the second. The third side, Yuri, uses the second side's archives, `02`, and a side can number its own with [`Sidebar.MixFileIndex`](/keys/sidebar.mixfileindex/). The archives are mounted in this order:

1. `E99SC<nn>.MIX` down to `E00SC<nn>.MIX`, cached, only while an expansion is enabled.
2. `SIDEC<nn>MD.MIX`, cached, where it exists.
3. `SIDEC<nn>.MIX`, cached. Required.
4. `E99SNC<nn>.MIX` down to `E00SNC<nn>.MIX`, not cached, only while an expansion is enabled.
5. `SIDENC<nn>.MIX`, not cached. Optional.
6. In a campaign only, one CD archive, not cached. Optional.

For the CD archive, a campaign mission first tries `E<xx>SCD<nn>.MIX` while an expansion is enabled, where `<xx>` is the mission's [`RequiredAddOn`](/keys/requiredaddon-scenarios/) number: a Firestorm mission tries `E01SCD01.MIX` or `E01SCD02.MIX`. Without that archive it mounts `SIDECD<nn>.MIX`, so an installation that keeps the expansion's members in the base archive still plays the expansion's campaign.

A campaign that finds neither CD archive still starts. The stock CD archives hold the score screen's picture and movie, so these must then come from another archive or folder:

- A score picture or score movie that is not found is left out.

Map selection between missions needs no artwork. It takes the next mission from `MAPSELMD.INI`, as [When the choice fails](/systems/campaign-progression/#when-the-choice-fails) describes.

Outside a match the game mounts the no-side archives in the same place: `E99SC00.MIX` down to `E00SC00.MIX` and `SIDEC00.MIX`, cached, then `E99SNC00.MIX` down to `E00SNC00.MIX` and `SIDENC00.MIX`, not cached. The expansion copies are mounted only while an expansion is enabled, and every one of these archives is optional. They are mounted at startup, give way to the player's side when a scenario or saved game loads, and are mounted again when a match ends and the menus return. [UI files](/systems/ui-files/#how-a-file-is-found) describes how a mod uses them for side-dependent interface files.

If a required side archive is missing, the game mounts the first side's archives instead. If those are missing too, the scenario or saved game fails to load, and a scenario reports that it cannot be read.

Speech archives follow the same pattern for the player's side, or in a campaign for the mission's [`SpeechSide`](/keys/speechside/): `E<xx>VOX<nn>.MIX` for each enabled expansion, then `SPEECH<nn>.MIX`. Their `<nn>` is always the side's position in the side list, so the third side's is `03`. None of them is required: Yuri's Revenge ships no speech archives and keeps its announcer's lines in `AUDIO.BAG`. None of the speech archives is cached.

## Caching

A cached archive holds all of its member data in memory from the moment it is cached. An uncached archive stays on disk, and a member is read from it when opened. The tables and lists above say which archives the game caches. Every archive's index is read when the archive is mounted, whether or not it is cached.

Whether an archive is cached decides how its members can be read:

- Many files are read only from cached archives. They include the shapes of object and animation types that are not [demand-loaded](/keys/demandload/), the game fonts, the theater palettes and the mouse cursor. A loose copy of such a file, or a copy in an archive mounted without caching, is not found.
- Any file the game opens by name can come from either kind of archive.

Some uncached archives also supply files of the first kind, by reading a member into memory the first time the game asks for it and keeping it. These are `ISOGENMD.MIX`, `ISOGEN.MIX` and the theater's two `ISO` archives, and, while a mod is active, the `EXPANDMD` archives and their replacements.

To replace a file of the first kind, put the replacement in `PCACHE.MIX` or an `ECACHE` archive. Do not also put a copy in an uncached archive that the game searches earlier and that does not do this: `PATCH.MIX`, or, for a file in an `ECACHE` archive while no mod is active, any `EXPANDMD` archive. The game finds that uncached copy first and treats the file as missing.

An archive may carry a digest of its member data. The game checks it when caching the archive and leaves the archive uncached if the digest does not match.

## File layout

An archive starts with a header, then its index, then the member data:

| Part | Contents |
| --- | --- |
| Flags | Optional. Two zero bytes, then a 16-bit field: bit 0 set means a digest follows the data, bit 1 set means the header and index are encrypted. An archive that does not start with two zero bytes has neither. |
| Header | The number of members, a 16-bit integer, then the size of the member data in bytes, a 32-bit integer. |
| Index | One 12-byte entry per member: the checksum of the member's name, the member's offset from the start of the data, and its size in bytes, each a 32-bit integer. |
| Data | The members' contents. Member data is never encrypted. |
| Digest | Present only when flag bit 0 is set. A 20-byte SHA-1 digest of the data. |

The checksum is computed from the member's name in upper case, without a path. Keep the index sorted by checksum in ascending order, compared as signed 32-bit integers. The game finds a member by binary search over the index, so an entry out of order may not be found. The order of the members in the data does not matter.

:::caution[A damaged archive is skipped]
An archive that is shorter than its header and index, or whose member count or data size is negative, is not mounted. A member whose offset or size is negative, or whose end lies past the end of the file, is left out of the search, so a request for it goes on to the next archive. A data size larger than the bytes after the index is cut to them, and one smaller than the members inside the file is raised to cover them.
:::
