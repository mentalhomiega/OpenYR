---
title: Take the placement ring's size from RadialIndicatorRadius
category: fix
release: 0.2.0
targets:
- type: key
  id: RadialIndicatorRadius
  effect: changed
credit: [MentalHomiega]
---

The ring shown while a structure is placed now has the radius [`RadialIndicatorRadius`](/keys/radialindicatorradius/) gives, and `0` hides it. Before, it always took the range of the structure's weapon, so Mental Omega's Mercury Network Uplink and tech centers, whose weapon only carries an effect, showed a ring.
