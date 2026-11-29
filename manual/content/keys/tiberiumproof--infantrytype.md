---
key: TiberiumProof
scope: infantrytype
label: Infantry tiberium-proof
see_also: [TiberiumDamageEnabled, "system:tiberium"]
when_omitted:
  kind: value
  value: "no"
---

```ini title="rulesmd.ini"
[E1] ; an InfantryType
TiberiumProof=yes
```

Without Ares tiberium damage, the game reads this flag and counts it in the rules checksum, but nothing acts on it: infantry take no [Tiberium damage](/systems/tiberium/#damage) whether it is set or not, and the `TIBERIUM_PROOF` [veteran ability](/systems/veterancy/#abilities) has no effect either.

With [`TiberiumDamageEnabled=yes`](/keys/tiberiumdamageenabled/), yes spares this infantry type from the hit it takes on entering tiberium, and so does the `TIBERIUM_PROOF` ability. An infantry type that does not write it is hurt.
