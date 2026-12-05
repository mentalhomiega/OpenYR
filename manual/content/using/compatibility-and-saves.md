---
title: Compatibility and save games
summary: How OpenTS lists and loads save games, and which save games a build accepts.
category: compatibility-migration
source_files:
  - README.md
  - code/loaddlg.cpp
  - code/saveload.cpp
  - code/savever.cpp
related:
  - type: using
    id: project-status
---

OpenTS uses the English Tiberian Sun 2.03 release as its inherited data and behavior baseline.

A build lists and loads only saves written by the same OpenTS version. Every save records a version stamp: the major, minor, and patch numbers of the version shown in the corner of the title screen. A prerelease label such as `-beta1` and the build details in parentheses after the number are not part of the stamp.

The load dialog skips any save whose stamp differs from the running build's. A save opened without the dialog is checked the same way and refused. For example, [`QuickLoad`](/commands/quickload/) shows that there is no quick save to load when the quick save has another stamp. [Save games](/formats/save-games/#what-is-checked) lists the other paths that check the stamp.

The campaign and skirmish load dialog lists only `.SAV` files. Saves from a game against other machines are listed separately, during a match; see [Loading during a match](/formats/save-games/#loading-during-a-match).

OpenTS cannot load saves from the original game. There is no converter for those saves or for saves from another OpenTS version, so finish or abandon a game in progress before you move to another version.

Development snapshots of one version share its stamp, but a save also records a save revision, which changes whenever a build stores the game differently. A snapshot lists a save of another revision as `(Incompatible)` and refuses to load it; see [What is checked](/formats/save-games/#what-is-checked). Finish or abandon a game in progress before replacing a snapshot.

Builds made before December 2026 also came as a 32-bit (`Win32`) build. A save that a 32-bit build wrote loads in the 64-bit build when its stamp and revision match. A 32-bit build cannot join a network game of the 64-bit build, because the two do not compute the same game, and a replay plays only on the platform that recorded it.
