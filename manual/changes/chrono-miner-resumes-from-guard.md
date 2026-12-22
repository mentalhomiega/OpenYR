---
title: "Send a Chrono Miner beside its refinery back to work"
category: fix
release: 0.2.0
targets:
- type: key
  id: Teleporter
  effect: changed
- type: system
  id: tiberium
  effect: changed
credit:
- MentalHomiega
---

A human player's `Teleporter=yes` harvester on guard next to one of its owner's refineries now takes up harvesting by itself, as in Yuri's Revenge. Before, it stood there until it got an order.
