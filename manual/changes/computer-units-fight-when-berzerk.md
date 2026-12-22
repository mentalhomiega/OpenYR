---
title: "Let a computer's maddened units attack each other"
category: fix
release: 0.2.0
targets:
- type: system
  id: target-selection
  effect: changed
- type: key
  id: Psychedelic
  effect: changed
- type: key
  id: ElectricAssault
  effect: changed
credit:
- MentalHomiega
---

A computer player's vehicles and soldiers hit by a `Psychedelic=yes` warhead, such as the Chaos Drone's gas, now attack each other as in Yuri's Revenge. Before, they dropped a friendly target on the next frame and hardly fired. A computer's Tesla Trooper also keeps its own Tesla Coil as a target while it charges it.
