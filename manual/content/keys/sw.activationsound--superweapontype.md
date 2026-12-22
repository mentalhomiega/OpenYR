---
key: SW.ActivationSound
scope: superweapontype
summary: "Plays a second sound at the target cell when the effect starts."
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: "none"
---

A sound from the sound list, played at the target cell when the effect starts, after any [`SW.Deferment=`](/keys/sw.deferment/). [`SW.Sound=`](/keys/sw.sound/) plays when the weapon is fired.

The sound takes the place of the behavior's stock one: `PsychicDominatorActivateSound` for `Type=PsychicDominator`, `DigSound` for `Type=MultiMissile`, and `StormSound` for `Type=LightningStorm`. A storm plays it for every player, not at the cell, when it breaks.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SW.ActivationSound=NukeSiren
```

See [Presentation](/systems/superweapons/#presentation).
