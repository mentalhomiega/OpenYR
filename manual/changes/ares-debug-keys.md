---
title: Add the Dump Types and Dump AI Base Plan commands and DebugKeysEnabled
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
credit: [MentalHomiega]
---

Two Ares debug commands write the AI trigger weights and the computer players' base plans to the debug log. `[GlobalControls] DebugKeysEnabled=no` turns them into a message.
