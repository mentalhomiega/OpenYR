---
key: DamageAirConsiderBridges
summary: "With yes, a blast on a bridge deck measures its height from the deck when deciding whether it reaches objects in the air."
see_also: [DamageAirThreshold]
when_omitted:
  kind: value
  value: "no"
---

`DamageAirConsiderBridges` goes in `[General]`. A warhead reaches flying objects only when it explodes more than its [`DamageAirThreshold`](/keys/damageairthreshold/) leptons above the ground. A blast on a bridge deck is 416 leptons above the ground under it, so with the default `no` it reaches flying objects even with a threshold of `0`. With `yes`, a blast at or above a deck's height over a bridge cell counts its height from the deck, so a blast on the deck counts as on the ground. An Ares key.

```ini title="rulesmd.ini"
[General]
DamageAirConsiderBridges=yes
```
