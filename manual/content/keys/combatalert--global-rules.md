---
key: CombatAlert
scope: global-rules
summary: "Turns combat alerts on for the whole game."
when_omitted:
  kind: value
  value: "no"
---

`CombatAlert` in `[AudioVisual]` is a Phobos key. With `yes`, a hit on one of the local player's objects can raise a radar event, and a voice or EVA line, as the other `CombatAlert.*` keys allow.

```ini title="rulesmd.ini"
[AudioVisual]
CombatAlert=yes
```
