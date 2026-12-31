---
title: End an EM pulse that was saved while it lasted
category: fix
release: 0.2.0
targets:
- type: system
  id: emp-pulse
  effect: changed
credit: [MentalHomiega]
---

An EM pulse on the map when the game was saved never ended after the load, and the cells round it stayed marked as pulsed. A loaded pulse now ends on its frame.
