---
title: Let ImmuneToEMP=no open infantry to EMP.Duration
category: fix
release: 0.2.0
targets:
- type: key
  id: ImmuneToEMP
  effect: changed
- type: key
  id: EMP.Duration
  effect: changed
- type: system
  id: emp-pulse
  effect: changed
credit:
- MentalHomiega
---

A warhead with an `EMP.Duration` now stuns infantry whose type sets [`ImmuneToEMP=no`](/keys/immunetoemp/), as in Ares, where only cyborgs were stunned before.
