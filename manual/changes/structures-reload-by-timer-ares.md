---
title: "Reload structures by their timer in Ares rules"
category: fix
release: 0.2.0
targets:
- type: key
  id: Ammo
  scope: aircrafttype
  effect: changed
- type: key
  id: EmptyReload
  scope: aircrafttype
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, a structure with an `Ammo` limit regains its shots by `Reload` and `EmptyReload`, as a vehicle does, and one placed with less than its full ammunition waits for the first shot, as in Ares. In Mental Omega a deployed Sweeper fired all three missiles at once instead of after 215 frames.
