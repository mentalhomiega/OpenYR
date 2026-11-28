---
key: Culling
summary: Makes a giant squid's grapple sink a weakened victim instead of damaging it.
see_also: [Parasite, Naval, Organic, Trainable, "system:parasites"]
when_omitted:
  kind: value
  value: "no"
---

On the weapon of a giant squid, `Culling=yes` on the [`Parasite=yes`](/keys/parasite/) warhead makes each bite sink a weak victim instead of damaging it. By default a victim in the red health band is sunk, and a victim in the yellow band is also sunk when the squid is elite. The health bands are the [`ConditionRed`](/keys/conditionred/) and [`ConditionYellow`](/keys/conditionyellow/) ratios of the victim's strength. The [thresholds and chances](#thresholds-and-chances) below change which victims are weak enough.

The squid comes out of the victim, and the victim sinks and dies without taking damage. A squid whose type is [`Trainable=yes`](/keys/trainable/) earns experience for the victim's cost, as for a kill. The squid is not paralyzed afterwards. If the victim belongs to the player, the unit-lost announcement plays.

Only a parasite whose type is both [`Naval=yes`](/keys/naval/) and [`Organic=yes`](/keys/organic/) reads the key. A victim that is not weak enough takes the bite as usual, and any other parasite ignores the key.

When the rules declare [`[ArmorTypes]`](/systems/armor-types/), a `Culling=yes` warhead on any other weapon kills a weak victim with the hit, as Ares does. The hit must come from an object, and it must be one that would damage the victim: a type with `Immune=yes`, or an armor the warhead does 0% to, is not culled. The victim dies as from any other fatal hit, and the firer gets the kill.

## Thresholds and chances

A victim is weak enough when its health is below the threshold for the firer's veterancy: [`Culling.RookieBelowHealth`](/keys/culling.rookiebelowhealth/), [`Culling.VeteranBelowHealth`](/keys/culling.veteranbelowhealth/) or [`Culling.EliteBelowHealth`](/keys/culling.elitebelowhealth/).

| Threshold | Victims culled |
| --- | --- |
| `1` to `100` | Those with less than that percentage of their full strength; a value above `100` counts as `100` |
| `0` | Those in the red band |
| `-1` | Those in the red or yellow band |
| `-2` or less | Any victim |

A weak victim is then culled with the firer's chance in percent: [`Culling.RookieChance`](/keys/culling.rookiechance/), [`Culling.VeteranChance`](/keys/culling.veteranchance/) or [`Culling.EliteChance`](/keys/culling.elitechance/), each defaulting to [`Culling.Chance`](/keys/culling.chance/), which defaults to `100`. The chance is rolled on every hit, so a victim that survives one roll can be culled by the next. A chance of `100` or more always culls and `0` or less never does. These keys are Ares keys; with them all omitted, culling works as described above.

Stock rules set `Culling=yes` on `ParasitePlus`, the warhead of `SquidGrab` and `SquidGrabE`.

```ini title="rules.ini"
[MYGRAB] ; a WarheadType registered in [Warheads]
Parasite=yes
Culling=yes ; a weak victim sinks at the squid's next bite
```
