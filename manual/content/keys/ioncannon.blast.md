---
key: IonCannon.Blast
summary: "The animation the ion cannon blast this warhead sets off plays on land."
see_also: [IonCannon, IonBlast, IonCannon.Beam]
when_omitted:
  kind: computed
  note: '`[General]` `IonBlast`.'
---

`IonCannon.Blast` is an Ares key for a warhead with [`IonCannon=yes`](/keys/ioncannon/). The blast the warhead sets off plays this animation, in place of [`IonBlast`](/keys/ionblast/), centered where it lands on land. Write `none` for no animation. A blast on water plays the last entry of [`SplashList`](/keys/splashlist/) instead, whatever this key says.

```ini title="rulesmd.ini"
[MyIonShellWH] ; example WarheadType
IonCannon=yes
IonCannon.Blast=none
```
