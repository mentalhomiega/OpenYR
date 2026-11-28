---
title: Order sidebar cameos by priority and type ID (CameoPriority, SortCameoByName)
category: feature
release: 0.2.0
targets:
- type: key
  id: CameoPriority
  effect: added
- type: key
  id: SortCameoByName
  effect: added
credit: [MentalHomiega]
---

A type or superweapon's `CameoPriority` now moves its cameo ahead of the others on its strip, and `SortCameoByName=yes` orders ties by type ID, as in Phobos. Without the keys the sidebar order is unchanged.
