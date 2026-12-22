---
title: "Keep a build limit from stopping a computer player's production"
category: fix
release: 0.2.0
targets:
- type: system
  id: production
  effect: changed
- type: key
  id: BuildLimit
  effect: changed
credit:
- MentalHomiega
---

A computer player that wants a second Tanya, or any other type at its build limit, builds it as in Yuri's Revenge. Before, its barracks refused the order on every frame and trained no soldier of any kind until the first one died. The same happened to its vehicles with a limited vehicle and to its aircraft with full helipads.
