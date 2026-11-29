---
key: TiberiumProof
scope: aircrafttype
label: Tiberium-proof
see_also: [TiberiumDamageEnabled, "system:tiberium"]
when_omitted:
  kind: computed
  note: "yes for a vehicle or aircraft type, no for an infantry type."
---

```ini title="rulesmd.ini"
[HTNK] ; a VehicleType
TiberiumProof=no
```

With Ares [`TiberiumDamageEnabled=yes`](/keys/tiberiumdamageenabled/), any vehicle or aircraft type can write this key; no lets the hit an object takes on entering tiberium hurt it. The `TIBERIUM_PROOF` veteran ability spares it either way. Without Ares tiberium damage the key changes nothing.
