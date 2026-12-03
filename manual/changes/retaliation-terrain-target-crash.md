---
title: Fix a crash when a computer unit attacking a tree is hit
category: fix
release: 0.2.0
targets:
- type: system
  id: target-selection
  effect: changed
credit:
- MentalHomiega
---

A computer-owned unit whose target was a terrain object, such as a tree, crashed the game when something damaged it, as it weighed that target against the attacker before returning fire. It now rates the tree by the armor of its terrain type, as Yuri's Revenge does, and returns fire when the attacker is the greater threat.
