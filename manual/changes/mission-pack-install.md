---
title: Add a mission pack from its zip with one click
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit: [MentalHomiega]
---

*Add pack* on the *Custom* side of the mission list takes the zip of a mission pack, and so does dropping the zip or a folder on the window there or on the Mods screen. The game recognizes the pack by its missions, lists and archives, finds the game it is for from its file names, leaves out programs and the files of the original launcher, writes the `mod.ini` the pack lacks, and ends with the pack's first mission ready to start. It asks only when the game is unclear or missing, the pack is installed already, or the drive is too full. *Rename* and *Remove* change the chosen pack. Mission packs have no check box on the Mods screen, as they are always on with their game.
