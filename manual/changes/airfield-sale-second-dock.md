---
title: Finish the sale of an airfield with an aircraft on a later dock
category: fix
release: 0.2.0
targets:
- type: key
  id: NumberOfDocks
  effect: changed
credit: [MentalHomiega]
---

A structure that is sold now breaks off contact with the units on all of its docks, as in Yuri's Revenge. Before, it only did so with the first dock, and the sale could wait for an aircraft on another one.
