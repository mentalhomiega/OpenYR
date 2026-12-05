---
key: CombatAlert.Interval
summary: "The frames the player's house waits between combat alerts."
when_omitted:
  kind: value
  value: "150"
---

`CombatAlert.Interval` in `[AudioVisual]` is a Phobos key. After an alert, the house raises no other for this many frames.

```ini title="rulesmd.ini"
[AudioVisual]
CombatAlert.Interval=300
```
