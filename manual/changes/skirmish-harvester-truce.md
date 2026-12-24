---
title: Offer the harvester truce in a skirmish
category: feature
release: 0.2.0
targets:
- type: format
  id: spawn-ini
  effect: changed
- type: key
  id: HarvesterImmune
  effect: changed
credit:
- MentalHomiega
---

The skirmish lobby has the Harvester Truce box that the LAN and online rooms have. It is off unless you tick it, and the lobby remembers it. A skirmish started from a launch file now follows `HarvesterTruce` in `[Settings]` too. A truce from an earlier network match no longer carries over into a skirmish.
