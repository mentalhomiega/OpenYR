---
title: Project status
summary: OpenYR is in play-testing, with skirmish and campaign missions of Yuri's Revenge and Red Alert 2 playable.
category: getting-started
source_files:
  - README.md
  - docs/BUILDING.md
related:
  - type: using
    id: build-and-run
  - type: using
    id: game-data
---

OpenYR is an open-source engine for *Red Alert 2: Yuri's Revenge*, built on the OpenTS rebuild of the Tiberian Sun engine. It targets Yuri's Revenge 1.001 and runs on 64-bit Windows.

OpenYR is in play-testing. Skirmish and the campaign missions of Yuri's Revenge and Red Alert 2 are playable. Scripted tests take those missions to a win by forcing what each map's triggers wait for, and a person has not played every mission to its end. Expect bugs and missing features. It is not yet a full replacement for the original game.

A skirmish or LAN game takes up to 16 players. Online play goes through CnCNet, from the Multiplayer menu.

## Releases

Releases are published on the [OpenYR releases page](https://github.com/mentalhomiega/OpenYR/releases). They contain no game assets, so you need your own installed copy of Yuri's Revenge. [Game data](/using/game-data/) covers where a developer build finds it.

## Toolchain and targets

- CMake with Visual Studio 2022
- 64-bit Windows
- C++20
- Debug and Release configurations

Both configurations build with the documented toolchain. [Build and run](/using/build-and-run/) gives the commands.
