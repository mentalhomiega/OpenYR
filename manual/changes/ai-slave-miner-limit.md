---
title: The Yuri computer player no longer builds Slave Miners without end
category: fix
release: 0.2.0
targets:
- type: system
  id: ai-base-building
  effect: changed
- type: key
  id: AISlaveMinerNumber
  effect: changed
credit: [MentalHomiega]
---

A computer player of Yuri's side now stops at its number of Slave Miners and goes on with its base, as in Yuri's Revenge. Where the ore was not beside the base, each new Slave Miner drove off and left its place in the base plan empty, so the house built another one every minute, with no war factory and no defences for the rest of the match. A structure that can pack up into a vehicle now fills the first free place of its type in the plan wherever it stands.
