---
key: SW.Sound
scope: superweapontype
summary: "Plays a sound at the target cell when the weapon is fired."
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: "none"
---

A sound from the sound list, played at the target cell. [`SW.ActivationSound=`](/keys/sw.activationsound/) plays when the effect starts. A genetic mutator with this key set skips `GeneticMutatorActivateSound`, and a `Type=PsychicReveal` weapon skips `PsychicRevealActivateSound`.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SW.Sound=NukeSiren
```

See [Presentation](/systems/superweapons/#presentation).
