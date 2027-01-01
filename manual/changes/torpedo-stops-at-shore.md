---
title: "Torpedoes stop where open water ends"
category: fix
release: 0.2.0
targets:
  - type: key
    id: Level
    scope: bullettype
    effect: changed
credit: [MentalHomiega]
---

A projectile with `Level=yes`, such as a torpedo, explodes on the first tile that is not open water, as in Yuri's Revenge. It used to go on over the shore.
