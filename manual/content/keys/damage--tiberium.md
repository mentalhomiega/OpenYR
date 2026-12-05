---
key: Damage
scope: tiberium
label: Tiberium contact damage
see_also: [TiberiumDamageEnabled, "system:tiberium"]
when_omitted:
  kind: computed
  note: "A tenth of the tiberium's `Power`, at least 1."
---

```ini title="rulesmd.ini"
[Riparius] ; a tiberium type
Damage=20
```

With Ares [`TiberiumDamageEnabled=yes`](/keys/tiberiumdamageenabled/), an object that is not tiberium-proof takes this much damage each time it reaches the centre of a cell of this tiberium. A value below 0 leaves the default in charge.
