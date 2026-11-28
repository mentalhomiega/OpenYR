---
title: Store refinery ore for silos as Ares does
category: feature
release: 0.2.0
targets:
- type: key
  id: Refinery.UseStorage
  effect: added
- type: key
  id: Message.SilosNeeded
  effect: added
credit: [MentalHomiega]
---

A refinery with `Refinery.UseStorage=yes` stores the ore harvesters unload in its owner's storage buildings, which pay it out when the house spends, as Tiberian Sun did; the purifier bonus still goes to the bank. The silos needed warning plays `EVA_SilosNeeded` and prints `Message.SilosNeeded` when the rules set it, and under Ares rules storage buildings with `PipScale=Tiberium` show their contents as pips. Refineries without the key pay out at once as before.
