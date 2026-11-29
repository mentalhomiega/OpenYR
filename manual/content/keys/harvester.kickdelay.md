---
key: Harvester.KickDelay
summary: "Idle frames before this slave miner vehicle sets off on its own; -1 for never."
see_also: [SlaveMinerKickFrameDelay, Harvester.ShortScan, "system:slave-miners"]
when_omitted:
  kind: computed
  note: "`[General]` `SlaveMinerKickFrameDelay`."
---

`Harvester.KickDelay` is an Ares key for a slave miner vehicle, a number of frames. A mobile miner that has stood idle this long goes to deploy by itself: a computer player's always, and a human player's when it stands on ore or has ore within its short scan. It replaces [`SlaveMinerKickFrameDelay`](/keys/slaveminerkickframedelay--global-rules/) for this type, and -1, or any value below 0, means it never wakes on its own and waits for orders.

```ini title="rulesmd.ini"
[SMIN] ; a VehicleType
Harvester.KickDelay=-1
```
