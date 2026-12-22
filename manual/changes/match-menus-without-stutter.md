---
title: Open the pause menu in a network match without a stutter
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

Opening the pause menu or the settings during a network match held the game up for every player, for up to half a second. The menus are now prepared while the match loads, each settings page is loaded when its tab is first chosen, and the map view is no longer drawn again in full as the menu opens and closes.
