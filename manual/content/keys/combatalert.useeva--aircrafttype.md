---
key: CombatAlert.UseEVA
scope: aircrafttype
summary: "Whether a combat alert with no voice to play speaks an EVA line for this type."
when_omitted:
  kind: value
  value: "the [AudioVisual] value"
---

`CombatAlert.UseEVA` is a Phobos key. When neither voice played, a combat alert speaks [`CombatAlert.EVA`](/keys/combatalert.eva/) if this is `yes`. It applies only with [`CombatAlert.MakeAVoice`](/keys/combatalert.makeavoice/).

```ini title="rulesmd.ini"
[MyTank] ; example VehicleType
CombatAlert.UseEVA=no
```
