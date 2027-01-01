---
title: Set exits, docks and turret facings of structures
category: feature
release: 0.2.0
targets:
- type: key
  id: BarracksExitCell
  effect: added
- type: key
  id: AircraftDockingDir
  effect: added
- type: key
  id: AircraftDockingDir.DefaultToPoseDir
  scope: buildingtype
  effect: added
- type: key
  id: AircraftDockingDir.DefaultToPoseDir
  scope: global-rules
  effect: added
- type: key
  id: StartFacing
  scope: buildingtype
  effect: added
- type: key
  id: StartFacing.Random
  effect: added
- type: key
  id: BuildingStartFacing
  effect: added
- type: key
  id: BuildingStartFacing.Random
  effect: added
credit: [MentalHomiega]
---

Structures in `rulesmd.ini` can set the cell where soldiers leave a barracks, the direction of docked aircraft, and the direction of a turret after placement.
