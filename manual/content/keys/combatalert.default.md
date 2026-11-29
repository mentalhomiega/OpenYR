---
key: CombatAlert.Default
summary: "Whether combat alerts are on for object types that do not say."
when_omitted:
  kind: value
  value: "yes, except for Insignificant and Spawned types"
---

`CombatAlert.Default` in `[AudioVisual]` is a Phobos key. It is the value of an object type's [`CombatAlert`](/keys/combatalert/#scope-aircrafttype) when the type does not set one. When it is not set either, the types with `Insignificant=yes` or `Spawned=yes` raise no alert and the others do.

```ini title="rulesmd.ini"
[AudioVisual]
CombatAlert.Default=yes
```
