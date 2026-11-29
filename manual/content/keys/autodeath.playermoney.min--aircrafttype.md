---
key: AutoDeath.PlayerMoney.Min
scope: aircrafttype
summary: "The object dies while its owner's money is at or above this."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "-1 (unused)"
---

`AutoDeath.PlayerMoney.Min` is a Phobos key. With only this key set (0 or above), the object dies while its owner's money, credits plus the value of stored ore and gems, is at or above it. With [`AutoDeath.PlayerMoney.Max`](/keys/autodeath.playermoney.max/) set as well, it dies while the money is between the two, ends included.
