---
key: CombatAlert.UseAttackVoice
scope: aircrafttype
summary: "Whether a combat alert plays this type's first VoiceAttack."
when_omitted:
  kind: value
  value: "the [AudioVisual] value"
---

`CombatAlert.UseAttackVoice` is a Phobos key. When no feedback voice played, a combat alert plays the first `VoiceAttack` entry of the object, if it has one and this is `yes`, and plays no EVA line. It applies only with [`CombatAlert.MakeAVoice`](/keys/combatalert.makeavoice/).

```ini title="rulesmd.ini"
[MyTank] ; example VehicleType
CombatAlert.UseAttackVoice=no
```
