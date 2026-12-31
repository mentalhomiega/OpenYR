---
title: Tell an overloaded PC from a fault in hang reports
category: feature
release: 0.2.0
targets:
- type: key
  id: HangSeconds
  effect: changed
credit:
- MentalHomiega
---

A hang report (`stall.txt`) gives the load of the PC during the stall, the priority of the game, what each thread was doing and, where one can be told, the likely cause. The lock the main thread waited for is read during the stall. Earlier reports read it afterwards and often called it free.
