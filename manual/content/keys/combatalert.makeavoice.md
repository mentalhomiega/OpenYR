---
key: CombatAlert.MakeAVoice
summary: "With no, combat alerts raise the radar event only."
when_omitted:
  kind: value
  value: "yes"
---

`CombatAlert.MakeAVoice` in `[AudioVisual]` is a Phobos key. With `no`, an alert makes the radar event and no sound.

```ini title="rulesmd.ini"
[AudioVisual]
CombatAlert.MakeAVoice=no
```
