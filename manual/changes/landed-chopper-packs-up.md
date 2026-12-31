---
title: Let a landed Siege Chopper pack up again
category: fix
release: 0.2.0
targets:
- type: key
  id: DeployToLand
  effect: changed
credit: [MentalHomiega]
---

A flying vehicle with `DeployToLand=yes` that was told to deploy while it hovered in place could stay deployed for good: the order to pack up waited for a movement that never ended. It now packs up at once, as in the original game. The Siege Choppers of a computer player were stuck this way after their first attack.
