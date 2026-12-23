---
title: Show the mods in force on the title screen
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit: [MentalHomiega]
---

The title screen did not say which mod was running, and with Mental Omega it had neither logo nor name. The names of the mods in force now stand beside the build number at the bottom left, or above it in the Classic menu style. A mod whose `mod.ini` has `Version=` under `[Mod]` shows that version after its name; Mental Omega and the Gedo Edition installed from now on record theirs.
