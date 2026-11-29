---
key: IonCannon
summary: "With yes, this warhead sets off an ion cannon blast where it goes off."
see_also: [IonCannon.Ripple, IonCannonDamage, IonCannonWarhead, IonBlast, IonBeam, "system:superweapons"]
when_omitted:
  kind: value
  value: "no"
---

`IonCannon` is an Ares key. With `IonCannon=yes`, each place the warhead goes off also gets the blast an ion cannon strike makes, in addition to the warhead's own damage:

- [`IonBlast`](/keys/ionblast/), or the warhead's [`IonCannon.Blast`](/keys/ioncannon.blast/), plays on land, or the last entry of [`SplashList`](/keys/splashlist/) on water, and [`IonBeam`](/keys/ionbeam/), or the warhead's [`IonCannon.Beam`](/keys/ioncannon.beam/), plays in either case;
- [`IonCannonDamage`](/keys/ioncannondamage/), or the warhead's [`IonCannon.Damage`](/keys/ioncannon.damage/), is dealt through [`IonCannonWarhead`](/keys/ioncannonwarhead/), or the warhead's [`IonCannon.Warhead`](/keys/ioncannon.warhead/), credited to no one, as the superweapon's blast is;
- the shockwave stops the infantry and vehicles it reaches and rocks voxel units unless the warhead has [`IonCannon.Rock=no`](/keys/ioncannon.rock/), for the frames [`IonCannon.Ripple`](/keys/ioncannon.ripple/) sets, all 79 when the warhead does not write it.

An animation or warhead that is not set is left out. The blast of the ion cannon warhead itself sets off no further blast, even when that warhead also has `IonCannon=yes`. A blast in progress is not saved, so one that lands just before a save is lost on loading.

```ini title="rulesmd.ini"
[MyIonShellWH] ; example WarheadType
IonCannon=yes
```
