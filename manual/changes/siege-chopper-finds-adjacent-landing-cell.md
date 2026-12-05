---
title: Siege Chopper finds a free land cell next to it when it cannot land
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit:
- MentalHomiega
---

A Siege Chopper told to deploy where it could not land never found a landing cell among the eight around it, so the deploy was always cancelled. It now lands on the first of those cells that is land and holds no other object, and deploys there.
