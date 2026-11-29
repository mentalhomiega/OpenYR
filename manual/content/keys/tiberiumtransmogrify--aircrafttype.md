---
key: TiberiumTransmogrify
scope: aircrafttype
label: Visceroid chance for this type
see_also: [TiberiumDamageEnabled, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`[General]` `TiberiumTransmogrify`."
---

```ini title="rulesmd.ini"
[E1] ; an InfantryType
TiberiumTransmogrify=100
```

This type's own chance, in percent, of coming back as a visceroid when Ares tiberium damage kills it, in place of the [`[General]` value](/keys/tiberiumtransmogrify/#scope-global-rules). A value below 0 leaves the `[General]` value in charge.
