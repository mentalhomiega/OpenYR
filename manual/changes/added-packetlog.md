---
title: Record packet times in network matches
category: feature
release: 0.2.0
targets:
- type: key
  id: PacketLog
  effect: added
- type: command
  id: launch:packet-log
  effect: added
credit:
- FridgeRr
---

`PacketLog=yes` in the `[Options]` section of `RA2MD.INI`, or the `-PACKETLOG` switch, records when each packet, frame and wait of a network match happens in a file in the `Debug` folder. `scripts/packet_waits.py` reads the players' files and says for each wait whether a lost packet, a late packet or a slow frame caused it. The setting does not change the match.
