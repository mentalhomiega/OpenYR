---
key: CombatAlert.UseFeedbackVoice
scope: aircrafttype
summary: "Whether a combat alert plays this type's first VoiceFeedback."
when_omitted:
  kind: value
  value: "the [AudioVisual] value"
---

`CombatAlert.UseFeedbackVoice` is a Phobos key. With `yes`, a combat alert plays the first `VoiceFeedback` entry of the object when it has one, and plays no other line. It applies only with [`CombatAlert.MakeAVoice`](/keys/combatalert.makeavoice/).

```ini title="rulesmd.ini"
[MyTank] ; example VehicleType
CombatAlert.UseFeedbackVoice=no
```
