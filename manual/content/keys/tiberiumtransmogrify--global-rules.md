---
key: TiberiumTransmogrify
scope: global-rules
label: Visceroid chance
see_also: [TiberiumDamageEnabled, SmallVisceroid, "system:tiberium"]
when_omitted:
  kind: value
  value: "0"
---

```ini title="rulesmd.ini"
[General]
TiberiumTransmogrify=40
```

With Ares [`TiberiumDamageEnabled=yes`](/keys/tiberiumdamageenabled/), an infantryman, vehicle or aircraft killed by the hit it takes on entering tiberium comes back as a neutral [`SmallVisceroid`](/keys/smallvisceroid/#scope-global-rules) at this percent chance, when the map sets `TiberiumDeathToVisceroid=yes` in `[Basic]` and the visceroid has room to stand there. Without Ares tiberium damage nothing reads it.
