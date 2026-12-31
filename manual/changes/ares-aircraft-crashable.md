---
title: Destroy an aircraft with Crashable=no in the air
category: fix
release: 0.2.0
targets:
- type: key
  id: Crashable
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, an aircraft with `Crashable=no` now explodes where it is destroyed and is gone, as Ares documents. Before, it began to crash all the same. One with a jumpjet locomotor, such as Mental Omega's Paradox Engine of the computer player, then stayed in the air for good with no strength, and a trigger that waits for its death never sprang. In rules without Ares armor types every aircraft still falls.
