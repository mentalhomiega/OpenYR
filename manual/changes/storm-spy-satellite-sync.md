---
title: Check every spy satellite when a storm starts
category: fix
release: 0.2.0
targets:
- type: key
  id: SpySat
  effect: changed
- type: system
  id: superweapons
  effect: changed
credit:
- MentalHomiega
---

When a lightning storm or an ion storm starts, or an ion storm ends, every machine of a network match now checks the radar and spy satellite of every house. Each machine checked the storm owner's only if he was its own player, so a match with a radar jammer close to his satellite could go out of sync for a moment and be reported.
