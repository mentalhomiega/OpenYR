---
title: Move slave miners only when it brings them closer to ore
category: fix
release: 0.2.0
targets:
- type: key
  id: SlaveMinerScanCorrection
  effect: changed
- type: key
  id: Harvester.ScanCorrection
  effect: changed
- type: system
  id: slave-miners
  effect: changed
credit: [MentalHomiega]
---

A deployed slave miner that has run out of nearby ore now packs up only when its new place is more than `SlaveMinerScanCorrection` cells closer to the new ore than the miner already is, as in Yuri's Revenge. Before, the length of the drive was compared, so a miner could pack up and move without coming closer to the ore.
