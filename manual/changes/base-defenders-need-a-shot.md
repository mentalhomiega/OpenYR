---
title: "Keep base defenders from chasing what they cannot shoot"
category: fix
release: 0.2.0
targets:
- type: system
  id: target-selection
  effect: changed
- type: system
  id: base-attacked
  effect: changed
credit:
- MentalHomiega
---

A computer player no longer sends a defender at an attacker that its first weapon may not fire at, as in Yuri's Revenge. Before, tanks were sent after a Floating Disc or a Kirov over the base.
