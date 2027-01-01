---
title: "Ground weapons no longer hit vehicles underground"
category: fix
release: 0.2.0
targets:
  - type: key
    id: AA
    scope: bullettype
    effect: changed
credit: [MentalHomiega]
---

A weapon whose projectile lacks `AA=yes` does not fire at a vehicle that travels underground, as in Yuri's Revenge. It used to go on firing at a target that had dug in.
