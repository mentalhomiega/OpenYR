---
title: Open the mission list without a long wait
category: performance
release: 0.2.0
targets:
- type: key
  id: MenuStyle
  scope: client-settings
  effect: changed
credit: [MentalHomiega]
---

The mission list reads only the name section of each mission's map. Before, it read every map in full each time the list opened, which froze the menu for about five seconds with Mental Omega and a large mission pack.
