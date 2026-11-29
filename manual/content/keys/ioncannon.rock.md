---
key: IonCannon.Rock
summary: "With no, the ion cannon blast this warhead sets off does not rock voxel units."
see_also: [IonCannon, IonCannon.Ripple]
when_omitted:
  kind: value
  value: "yes"
---

`IonCannon.Rock` is an Ares key for a warhead with [`IonCannon=yes`](/keys/ioncannon/). With `IonCannon.Rock=no`, the blast's shockwave leaves the voxel units it reaches level instead of tilting them away from the blast. It still stops the infantry and vehicles it reaches, and the shockwave still shows.

```ini title="rulesmd.ini"
[MyIonShellWH] ; example WarheadType
IonCannon=yes
IonCannon.Rock=no
```
