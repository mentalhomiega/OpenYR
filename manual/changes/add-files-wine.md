---
title: Adding files to a mod on Linux
category: fix
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit: [MentalHomiega]
---

Adding files to an installed mod no longer closes the game on Wine 9.0 when the `Mods` folder is on a drive that cannot link files, such as an exFAT card.
