---
title: Keep a shut-down transport in place while a passenger walks to it
category: fix
release: 0.2.0
targets:
- type: key
  id: Operator
  effect: changed
- type: system
  id: transports
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A vehicle that was shut down for want of its `Operator` drove off toward a passenger that was crossing a bridge or stood in an area it could not walk from. The two could miss each other for good, so in the Mental Omega mission Power Hunger Morales never boarded his Borillo. The vehicle now stays where it is.
