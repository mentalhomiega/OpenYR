---
key: IonCannon.Beam
summary: "The second animation the ion cannon blast this warhead sets off plays."
see_also: [IonCannon, IonBeam, IonCannon.Blast]
when_omitted:
  kind: computed
  note: '`[General]` `IonBeam`.'
---

`IonCannon.Beam` is an Ares key for a warhead with [`IonCannon=yes`](/keys/ioncannon/). The blast the warhead sets off plays this animation, in place of [`IonBeam`](/keys/ionbeam/), centered where it lands, on land and on water alike. Write `none` for no animation.

```ini title="rulesmd.ini"
[MyIonShellWH] ; example WarheadType
IonCannon=yes
IonCannon.Beam=none
```
