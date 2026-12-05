---
key: Degrade.Percentage
scope: global-rules
label: 'Low-power wear floor'
see_also: [Degrade.Enabled, ConditionYellow, "system:low-power-degrade"]
when_omitted:
  kind: computed
  note: "`[AudioVisual]` `ConditionYellow`."
---

```ini title="rulesmd.ini"
[General]
Degrade.Percentage=0.25
```

`Degrade.Percentage` in `[General]` is an Ares key for [low-power structure wear](/systems/low-power-degrade/). A structure wears down only while its strength is above this share of its full strength, so with the default yellow health level it stops where its health bar turns yellow. 1.0 means no wear at all, 0.0 wear until it is destroyed. A structure type's own `Degrade.Percentage` replaces this value for that type.
