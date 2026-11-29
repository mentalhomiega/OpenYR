---
key: Degrade.Percentage
summary: "The share of full strength down to which structures wear in low power."
see_also: [Degrade.Enabled, ConditionYellow, "system:low-power-degrade"]
when_omitted:
  kind: computed
  note: "`[AudioVisual]` `ConditionYellow`."
---

`Degrade.Percentage` in `[General]` is an Ares key for [low-power structure wear](/systems/low-power-degrade/). A structure wears down only while its strength is above this share of its full strength, so with the default yellow health level it stops where its health bar turns yellow. 1.0 means no wear at all, 0.0 wear until it is destroyed.

A structure type can write its own `Degrade.Percentage`, which replaces the `[General]` value for that type.

```ini title="rulesmd.ini"
[General]
Degrade.Percentage=0.25
```
