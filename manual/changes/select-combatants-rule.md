---
title: Let Select Combatants follow IsSelectableCombatant
category: fix
release: 0.2.0
targets:
- type: key
  id: IsSelectableCombatant
  effect: changed
- type: command
  id: CombatantSelect
  effect: changed
credit:
- MentalHomiega
---

The Select Combatants command picks the units whose type has `IsSelectableCombatant=yes`, as in Yuri's Revenge. Before, it went by `Trainable`, so it left out attack dogs, Crazy Ivans, Terror Drones, Chaos Drones, Masterminds and Robot Tanks, and in Mental Omega such units as the Duplicant, the Bloatick and the Deviatress. War Miners, Slave Miners, submarines and the Nighthawk, which do not have the key, are no longer picked.
