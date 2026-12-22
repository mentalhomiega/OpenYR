---
title: "Send a Slave Miner to an ore field"
category: fix
release: 0.2.0
targets:
- type: system
  id: slave-miners
  effect: changed
- type: key
  id: ResourceGatherer
  effect: changed
- type: key
  id: ResourceDestination
  effect: changed
credit:
- MentalHomiega
---

A vehicle that sets both `ResourceGatherer=yes` and `ResourceDestination=yes` now shows the harvest cursor over ore. It answers with its `VoiceHarvest`, drives to the nearest place by the ordered ore where its structure fits, and deploys there on arrival, as in Yuri's Revenge. A deployed one that packs up for an ore cell does the same. Before, the order was an ordinary move, and the miner stood on the ore until it chose a place of its own.
