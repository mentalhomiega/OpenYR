---
title: Give one answer for an attack on an invisible object in a network match
category: fix
release: 0.2.0
targets:
- type: key
  id: Invisible
  effect: changed
credit:
- MentalHomiega
---

Whether an object may fire at one whose type has `Invisible=yes` now depends on the attacking house alone. It depended on whose screen the game ran on, so a network match with such a type went out of sync when one was attacked.
