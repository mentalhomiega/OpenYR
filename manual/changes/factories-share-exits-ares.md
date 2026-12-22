---
title: "Share the exits of different war factories in Ares rules"
category: fix
release: 0.2.0
targets:
- type: system
  id: production
  effect: changed
- type: key
  id: WeaponsFactory
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, a war factory that is still letting a vehicle out passes the next one to any other idle war factory of the house, as in Ares, and not only to one of the same type.
