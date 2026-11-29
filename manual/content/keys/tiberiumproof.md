---
key: TiberiumProof
summary: Spares an object from Ares tiberium damage; without it, the key changes nothing.
see_also: ["system:tiberium", "Power"]
when_omitted:
  kind: value
  value: "no"
---

Without Ares tiberium damage, the game reads this flag and counts it in the rules checksum, but nothing acts on it: infantry take no [Tiberium damage](/systems/tiberium/#damage) whether it is set or not, and the `TIBERIUM_PROOF` [veteran ability](/systems/veterancy/#abilities) has no effect either.

With [`TiberiumDamageEnabled=yes`](/keys/tiberiumdamageenabled/), any infantry, vehicle or aircraft type can write it, and yes spares the type from the hit an object takes on entering tiberium; so does the `TIBERIUM_PROOF` ability. An infantry type that does not write it is hurt, and any other type is spared.
