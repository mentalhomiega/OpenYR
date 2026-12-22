---
key: SW.AffectsTarget
scope: superweapontype
summary: "Chooses which cells and objects an iron curtain, chronosphere, genetic mutator, psychic dominator or sonar pulse affects."
see_also: ["system:superweapons"]
when_omitted:
  kind: computed
  note: "Everything; infantry and units for a chronosphere or psychic dominator; water for a sonar pulse"
---

The list takes the same names as [`SW.RequiresTarget=`](/keys/sw.requirestarget/). A `Type=IronCurtain` weapon protects only objects of the listed kinds, on cells of the listed ground. A `Type=ChronoSphere` or `Type=PsychicDominator` weapon affects only infantry and vehicles unless the key is set, and `all` or `none` lifts every restriction. A `Type=GeneticConverter` weapon without `MutateExplosion=yes` reads only `land` and `water` from the list. A `Type=SonarPulse` weapon decloaks only what is on water unless the key is set. Other behaviors ignore the key.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SW.AffectsTarget=units,buildings
```

See [Aiming rules](/systems/superweapons/#aiming-rules).
