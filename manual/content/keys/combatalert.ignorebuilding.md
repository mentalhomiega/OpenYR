---
key: CombatAlert.IgnoreBuilding
summary: "With yes, structures raise no combat alerts."
when_omitted:
  kind: value
  value: "yes"
---

`CombatAlert.IgnoreBuilding` in `[AudioVisual]` is a Phobos key. With `yes`, a structure raises no combat alert unless it undeploys into a vehicle and covers one cell, or its type sets [`CombatAlert.NotBuilding`](/keys/combatalert.notbuilding/) to `yes`. With `no`, structures follow the other rules.

```ini title="rulesmd.ini"
[AudioVisual]
CombatAlert.IgnoreBuilding=no
```
