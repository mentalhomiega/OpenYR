---
title: Let a railgun without AmbientDamage hurt only its target
category: fix
release: 0.2.0
targets:
- type: key
  id: AmbientDamage
  effect: changed
credit: [MentalHomiega]
---

With Ares rules, the beam of a railgun with `AmbientDamage=0` now hurts nothing on its way, as in Mental Omega. Before, it took one point of strength from everything it touched, its target included. Stock rules are unchanged.
