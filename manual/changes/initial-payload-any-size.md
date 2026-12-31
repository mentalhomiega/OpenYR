---
title: Fill an initial payload whatever the size of its passengers
category: fix
release: 0.2.0
targets:
- type: key
  id: InitialPayload.Types
  scope: aircrafttype
  effect: changed
credit:
- MentalHomiega
---

A vehicle with `InitialPayload.Types` starts with the passengers it names, up to its `Passengers`, without a check of their `Size` against its `SizeLimit`. Mental Omega's Draco Drone Tank carries its Autoturret again and leaves it behind when it is destroyed. Before, the tank was made without it.
