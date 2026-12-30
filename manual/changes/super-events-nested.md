---
title: Spring every trigger on a super weapon that sets off another
category: fix
release: 0.2.0
targets:
- type: system
  id: phobos-scripting
  effect: changed
credit: [MentalHomiega]
---

When a trigger that waits for a super weapon fires another super weapon, the other triggers that wait for the first one spring as well. Before, they missed it.
