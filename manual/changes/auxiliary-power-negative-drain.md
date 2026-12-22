---
title: Count negative auxiliary power as power used
category: fix
release: 0.2.0
targets:
- type: action
  id: TACTION_AUXILIARY_POWER
  effect: changed
- type: mission
  id: TMISSION_AUXILIARY_POWER
  effect: changed
credit: [MentalHomiega]
---

A house whose auxiliary power adds up to less than zero is now on low power even when its structures use no power. The missing power counts as power the house uses. It used to be taken from the output alone, and a house that used nothing still counted as fully powered. In Mental Omega's Hysteria the second objective could complete without the 4000 power it asks for, and in Reality Check the computer's air attacks ignored the pause the map sets between them.
