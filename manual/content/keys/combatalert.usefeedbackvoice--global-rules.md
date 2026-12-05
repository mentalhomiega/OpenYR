---
key: CombatAlert.UseFeedbackVoice
scope: global-rules
summary: "Whether a combat alert plays the object's feedback voice, when its type does not say."
when_omitted:
  kind: value
  value: "yes"
---

This Phobos key is the value [`CombatAlert.UseFeedbackVoice`](/keys/combatalert.usefeedbackvoice/#scope-aircrafttype) takes on a type that does not set it.

```ini title="rulesmd.ini"
[AudioVisual]
CombatAlert.UseFeedbackVoice=yes
```
