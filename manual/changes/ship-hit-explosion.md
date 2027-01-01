---
title: Show the explosion of a shot that hits a ship
category: fix
release: 0.2.0
targets:
- type: key
  id: SplashList
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A Conventional warhead that hits a naval vehicle on the surface shows its `AnimList` animation, as in Yuri's Revenge. Before, every such hit showed a `SplashList` animation. Shots that fall into open water still splash.
