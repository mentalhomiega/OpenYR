---
title: Read Culling.BelowHealth for every veterancy
category: fix
release: 0.2.0
targets:
- type: key
  id: Culling.BelowHealth
  effect: added
credit:
- MentalHomiega
---

A warhead with [`Culling=yes`](/keys/culling/) can set [`Culling.BelowHealth`](/keys/culling.belowhealth/) as the health threshold for all three firer veterancy levels, the way Mental Omega does. Before, only the per-rank keys were read, so such a warhead culled nothing in Ares rules.
