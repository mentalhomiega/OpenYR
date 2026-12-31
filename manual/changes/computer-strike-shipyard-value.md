---
title: Rate shipyards apart from war factories for computer strikes
category: fix
release: 0.2.0
targets:
- type: key
  id: AIIonCannonWarFactoryValue
  effect: changed
- type: system
  id: superweapons
  effect: changed
credit: [MentalHomiega]
---

A computer player no longer counts a shipyard as a war factory when it picks the target of a nuclear missile or lightning storm, as in Yuri's Revenge. Before, a shipyard was hit as often as a war factory, a construction yard or a power plant.
