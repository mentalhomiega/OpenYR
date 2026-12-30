---
title: Draw no defence range ring around a support power structure
category: fix
release: 0.2.0
targets:
- type: key
  id: ShowDefenceRange
  effect: changed
- type: key
  id: RadialIndicatorRadius
  effect: changed
credit: [MentalHomiega]
---

A selected structure whose weapon only a superweapon fires, such as Mental Omega's Nuclear Reactor, no longer draws the ring of the Defence range option. A structure with `RadialIndicatorRadius=0` draws none either.
