---
title: Add the Ares debug commands and DebugKeysEnabled
category: feature
release: 0.2.0
targets:
- type: key
  id: DebugKeysEnabled
  effect: added
- type: command
  id: DumpTypes
  effect: added
- type: command
  id: DumpAIBasePlan
  effect: added
- type: command
  id: MapSnapshot
  effect: added
credit: [MentalHomiega]
---

Three Ares debug commands write the AI trigger weights and the computer players' base plans to the debug log and save the game as a map file. `[GlobalControls] DebugKeysEnabled=no` turns them into a message.
