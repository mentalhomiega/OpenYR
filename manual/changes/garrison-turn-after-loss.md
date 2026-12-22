---
title: "Keep a garrison shooting after one of its soldiers is killed"
category: fix
release: 0.2.0
targets:
- type: system
  id: garrisons
  effect: changed
credit:
- MentalHomiega
---

A garrison goes on firing when a shot that passes through the structure (`UC.PassThrough`) kills one of its soldiers. Before, when the last soldier in the order had the turn to fire, the structure lost its weapon until someone else moved in. In Mental Omega one of two soldiers killed by a Riot Trooper could silence a bunker.
