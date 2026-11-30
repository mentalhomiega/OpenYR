---
key: CombatAlert.SuppressIfInScreen
summary: "With yes, no combat alert comes for an object that is on the screen."
when_omitted:
  kind: value
  value: "yes"
---

`CombatAlert.SuppressIfInScreen` in `[AudioVisual]` is a Phobos key. An object counts as on the screen when its position is inside the visible map area.

```ini title="rulesmd.ini"
[AudioVisual]
CombatAlert.SuppressIfInScreen=no
```
