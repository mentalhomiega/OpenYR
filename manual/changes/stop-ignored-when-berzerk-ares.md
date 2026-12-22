---
title: "Ignore the Stop command for a berzerk unit in Ares rules"
category: fix
release: 0.2.0
targets:
- type: system
  id: target-selection
  effect: changed
- type: key
  id: Psychedelic
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, a unit under a `Psychedelic=yes` warhead ignores the Stop command, as in Ares. Before, its owner could keep it from attacking by pressing Stop again and again.
