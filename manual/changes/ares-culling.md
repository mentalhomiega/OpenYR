---
title: Add Ares culling thresholds and culling on any weapon
category: feature
release: 0.2.0
targets:
- type: key
  id: Culling.RookieBelowHealth
  effect: added
- type: key
  id: Culling.VeteranBelowHealth
  effect: added
- type: key
  id: Culling.EliteBelowHealth
  effect: added
- type: key
  id: Culling.RookieChance
  effect: added
- type: key
  id: Culling.VeteranChance
  effect: added
- type: key
  id: Culling.EliteChance
  effect: added
- type: key
  id: Culling.Chance
  effect: added
- type: key
  id: Culling
  effect: changed
credit: [MentalHomiega]
---

The `Culling.*BelowHealth` and `Culling.*Chance` keys set which victims a `Culling=yes` warhead culls for each firer veterancy. Under Ares rules a `Culling=yes` warhead on any weapon kills a weak victim outright. With the keys omitted, the giant squid culls as before.
