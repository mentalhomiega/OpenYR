---
title: Keep a vehicle blocked at a tunnel mouth on the map
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit: [MentalHomiega]
---

A vehicle at the mouth of a tunnel whose first move was blocked, and which then took the tunnel instead, was put outside the map: it was lost, or the game crashed. It now drives into the tunnel.
