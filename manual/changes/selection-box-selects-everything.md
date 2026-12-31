---
title: Select everything in a selection box by default
category: fix
release: 0.2.0
targets:
- type: key
  id: CombatSelectionFirst
  effect: changed
- type: key
  id: SettingsRevision
  effect: added
credit:
- MentalHomiega
---

A selection box and the Select View command now select every unit they hold, including engineers and ore miners, as Yuri's Revenge does. [`CombatSelectionFirst`](/keys/combatselectionfirst/) is off by default. The old default was stored in every settings file, so it is turned off once in a file from an earlier version. The setting can be turned on again on the Debug tab.
