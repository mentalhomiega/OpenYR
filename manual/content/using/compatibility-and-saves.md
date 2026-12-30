---
title: Compatibility and save games
summary: How OpenYR lists and loads save games, and which save games a build accepts.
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

The data and behavior baseline is Yuri's Revenge 1.001.

A build lists and loads only saves that carry its own version stamp. The stamp is the engine's major, minor and patch numbers, currently `0.2.0`, which the [debug log](/using/debug-logging/) prints on its `Version` line. It is not the release name in the corner of the title screen, such as `Beta 37`, and releases with the same three numbers share a stamp. A prerelease label such as `-beta1` is not part of it.

The load dialog skips any save whose stamp differs from the running build's. A save opened without the dialog is checked the same way and refused. For example, [`QuickLoad`](/commands/quickload/) shows that there is no quick save to load when the quick save has another stamp. [Save games](/formats/save-games/#what-is-checked) lists the other paths that check the stamp.

The campaign and skirmish load dialog lists only `.SAV` files. Saves from a game against other machines are listed separately, during a match; see [Loading during a match](/formats/save-games/#loading-during-a-match).

OpenYR cannot load saves from the original game. There is no converter for those saves or for saves with another stamp.

A save also records a save revision, which changes whenever a build stores the game differently, including from one release to the next. A build reads its own revision and may read earlier ones. It lists a save of any other revision as `(Incompatible)` and refuses to load it; [What is checked](/formats/save-games/#what-is-checked) names the revisions this build reads. The update panel of the title menu says when an update cannot load the saves of the running build.

Builds made before December 2026 also came as a 32-bit (`Win32`) build. A save that a 32-bit build wrote loads in the 64-bit build when its stamp and revision match. A 32-bit build cannot join a network game of the 64-bit build, because the two do not compute the same game, and a replay plays only on the platform that recorded it.
