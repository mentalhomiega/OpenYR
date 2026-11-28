---
key: AutoDeath.PlayerMoney.Max
scope: aircrafttype
summary: "The object dies while its owner's money is at or below this."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "-1 (unused)"
---

`AutoDeath.PlayerMoney.Max` is a Phobos key. The owner's money is its credits plus the value of its stored ore and gems. With only this key set (0 or above), the object dies while the money is at or below it. With [`AutoDeath.PlayerMoney.Min`](/keys/autodeath.playermoney.min/) set as well, it dies while the money is between the two, ends included; a `Min` above `Max` therefore never kills.
