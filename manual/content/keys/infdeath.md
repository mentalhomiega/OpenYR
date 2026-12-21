---
key: InfDeath
summary: The death sequence an infantryman killed by the warhead performs.
see_also: [DeadBodies, DeathAnims, InfantryExplode, FlamingInfantry, InfantryHeadPop, InfantryNuked, InfantryVirus, InfantryBrute, "system:laser-fences"]
when_omitted:
  kind: value
  value: "0"
---

The value selects one of eleven deaths:

| Value | Result |
| --- | --- |
| `0` | The soldier is removed at once, with no death sequence |
| `1` | The soldier plays its gun death sequence |
| `2` | The soldier plays its explosion death sequence |
| `3` | The soldier is removed and leaves the [`InfantryExplode`](/keys/infantryexplode/) animation |
| `4` | The soldier is removed and leaves the [`FlamingInfantry`](/keys/flaminginfantry/) animation |
| `5` | The soldier is removed and leaves the electrocution animation |
| `6` | The soldier is removed and leaves the [`InfantryHeadPop`](/keys/infantryheadpop/) animation |
| `7` | The soldier is removed and leaves the [`InfantryNuked`](/keys/infantrynuked/) animation |
| `8` | The soldier is removed and leaves the [`InfantryVirus`](/keys/infantryvirus/) animation |
| `9` | On ground infantry can walk on or on a bridge, with a free spot in the cell and no structure there, the soldier is removed and leaves the [`InfantryMutate`](/keys/infantrymutate/) animation, which becomes a new infantryman of the attacker's house. Otherwise he plays his explosion death sequence, as for `2` |
| `10` | The soldier is removed and leaves the [`InfantryBrute`](/keys/infantrybrute/) animation |

A death that names an animation the rules leave unset removes the soldier without one.

A type with [`DeathAnims=`](/keys/deathanims/#scope-infantrytype) takes its animation from that list at this value instead, and the soldier is removed at once.

Any other value behaves as `0`.

```ini title="rules.ini"
[MyFlameWH] ; example WarheadType
InfDeath=4
```

A soldier that plays a death sequence stays in place until the sequence ends, and is then removed. At that point it drops a corpse from its type's own [`DeadBodies`](/keys/deadbodies/#scope-infantrytype), or from the shared [`DeadBodies`](/keys/deadbodies/#scope-global-rules) unless its type sets [`NotHuman=yes`](/keys/nothuman/). A soldier removed at once leaves no corpse.

These deaths ignore the warhead's value:

- A prone cyborg or a jump-jet infantryman leaves the `InfantryExplode` animation.
- A soldier that falls from a height and dies over water leaves a wake and a splash.
- A soldier killed by a [laser fence](/systems/laser-fences/) dies as if the value were `5`.
- A soldier killed while parachuting dies as if the value were `3`.
- A [`NotHuman=yes`](/keys/nothuman/) soldier without `DeathAnims=` plays its gun death, unless it was parachuting.

A cyborg killed by forced damage is removed at once, whatever the value. With `1` or `2` its death sequence starts, but the body disappears in the same game frame.

:::caution[The electrocution animation is fixed to a slot]
`InfDeath=5` plays the animation [`InfantryElectrocuted`](/keys/infantryelectrocuted/) names. Without it, it plays the second animation in the [`[Animations]` list](/formats/rules-registries/), which is `ELECTRO` in the shipped rules; under Ares rules an animation named `ELECTRO` is looked for first. Inserting, removing or reordering entries ahead of that position changes what an electrocuted soldier leaves behind.
:::

:::caution[A burning soldier uses the viewer's colors]
The `FlamingInfantry` animation of `InfDeath=4` is drawn in the local player's color scheme, not the dead soldier's house colors. The same death therefore looks different on each player's screen.
:::
