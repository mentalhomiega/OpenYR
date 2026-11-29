---
title: Kill the passengers of an exploding transport
category: fix
release: 0.2.0
targets:
- type: system
  id: destruction-and-debris
  effect: changed
- type: system
  id: transports
  effect: changed
credit: [MentalHomiega]
---

An object that is `Explodes=yes`, holds the explodes ability, or dies while its current weapon is `Suicide=yes` now kills its passengers, credited to the attacker, just before its death weapon goes off, as gamemd's `TechnoClass::ReceiveDamage` does at 0x702603. Before, the passengers of such a vehicle got out as from any other destroyed vehicle.
