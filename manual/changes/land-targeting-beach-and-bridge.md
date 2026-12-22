---
title: "Fire a Boomer's missiles at beaches and bridges"
category: fix
release: 0.2.0
targets:
- type: key
  id: LandTargeting
  effect: changed
credit:
- MentalHomiega
---

A `LandTargeting=2` object now fires its secondary weapon at a beach cell, and a naval one at a bridge over water, as in Yuri's Revenge. Before, a Boomer told to fire at either came close and used its torpedoes. The rule for land cells no longer needs a naval type.
