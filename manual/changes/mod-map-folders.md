---
title: Find a mod's lobby maps in the folders its map list names
category: fix
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit: [MentalHomiega]
---

The lobbies now find a mod's maps in the folders its map list names, such as Mental Omega's `MapsMO\Standard`. Before, only maps at the top of the mod's folder were found, so a Mental Omega folder copied in as downloaded offered almost none of its maps.
