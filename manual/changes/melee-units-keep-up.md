---
title: "Let dogs and other melee units keep up with their target"
category: fix
release: 0.2.0
targets:
- type: system
  id: target-selection
  effect: changed
credit:
- MentalHomiega
---

A soldier with `CloseRange=yes`, or an object whose first weapon reaches two cells or less, now looks at its target's place again sooner while it is from 1.1 to 3 cells away: twice as often under an attack order and six times as often on area guard, as in Yuri's Revenge. Before, an Attack Dog, Terror Drone, Brute or Giant Squid ran to where its target had been and stood there for up to 41 frames.
