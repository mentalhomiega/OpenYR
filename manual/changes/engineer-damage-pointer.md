---
title: Show a pointer for an engineer over a structure it cannot capture yet
category: fix
release: 0.2.0
targets:
- type: key
  id: EngineerCaptureLevel
  effect: changed
- type: system
  id: capture
  effect: changed
credit:
- MentalHomiega
---

An engineer over an enemy structure that is stronger than `EngineerCaptureLevel` now shows the detonate pointer, or the cursor `[MouseCursors]` defines as `EngineerDamage`, as Ares does. The pointer used to stay as it was over the last thing, so in Mental Omega an engineer often kept the plain arrow over an enemy oil derrick, as in Veil of Maya. The click gives the same order as before. In a campaign mission, and in a match with the Multi Engineer option off, one engineer captures any such structure, and the pointer is the enter cursor.

The Ares names `TogglePower`, `NoTogglePower`, `Tote`, `TakeVehicle` and `UnitRepair` work in `[MouseCursors]` too. A structure whose power can be switched shows the power pointer instead of the disallowed one, and under Ares rules a carryall over a vehicle it can lift shows the lift pointer.
