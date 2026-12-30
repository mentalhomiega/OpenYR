---
title: Pause before the announcer repeats a line
category: feature
release: 0.2.0
targets:
- type: format
  id: eva-ini
  effect: changed
credit: [MentalHomiega]
---

The announcer no longer speaks the same line again within 5 seconds of its end, so a lost group does not say "Unit lost" over and over. `RepeatPause=` in EVAMD.INI sets the pause, for all lines under `[General]` or for one line in its own section, and 0 speaks every line. Lines a mission's triggers ask for, completed objectives and lines of `CRITICAL` priority are never held back. Lines that bring news each time, such as "Construction complete", "Unit ready" and "Player defeated", have no pause.
