---
title: Keep vehicles that are armed once deployed in a selection box
category: fix
release: 0.2.0
targets:
- type: key
  id: CombatSelectionFirst
  effect: changed
credit:
- MentalHomiega
---

With `CombatSelectionFirst=yes`, a selection box leaves out unarmed units when it holds combat units. It also left out a vehicle whose weapon comes with the structure it deploys into, such as the Hazequad of Mental Omega. Such a vehicle now counts as a combat unit.
