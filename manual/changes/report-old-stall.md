---
title: Keep an old short freeze from naming a problem report
category: fix
release: 0.2.0
targets:
- type: system
  id: out-of-sync-recovery
  effect: changed
credit: [MentalHomiega]
---

A problem report written in the game was filed as a freeze when the game had stalled at any time before, even for a moment in the menus. It is filed as a freeze or a crash now only when one happened in the last five minutes. The report of an earlier one goes along as an extra text file with its time in the name.
