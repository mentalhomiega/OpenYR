---
title: A mod can add faction tints to the modern menus
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

The modern menus take their colours from a faction tint, and the list is no longer fixed at Allied, Soviet and Yuri. A mod lists more in `Tints=` of the `[Menu]` section of its `mod.ini` and describes each in a `[MenuTint.<name>]` section with an `Accent` colour and, if it likes, a `Name` and a `Logo` picture from its own files. The game knows `Epsilon` and `Foehn`, so a Mental Omega mod only names them. The Menu theme setting lists the added tints and the Random choice draws from them. Without such a mod the menus show the three shipped tints, as before.

The menus also have a new look: cut-corner frames in the faction's colour round dark tinted panels, with small capital headings and a brighter confirming button. The Soviet tint is now a true red.
