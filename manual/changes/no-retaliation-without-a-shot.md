---
title: "Stay put when hit by something the weapon cannot shoot"
category: fix
release: 0.2.0
targets:
- type: system
  id: target-selection
  effect: changed
- type: key
  id: AA
  effect: changed
credit:
- MentalHomiega
---

An object no longer takes an attack order on an attacker that its weapon may not fire at, as in Yuri's Revenge. A tank on guard that a Floating Disc, a Kirov, a Siege Chopper or a Rocketeer hits keeps its place. Before, only an attacking aircraft was tested, so the tank drove after the others and lost the order again within 16 frames. A tank that a V3 rocket or a Boomer missile hits also keeps its place, as it turns on the missile, which is gone at once. Before, it scattered.
