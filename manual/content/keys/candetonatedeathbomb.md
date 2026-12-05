---
key: CanDetonateDeathBomb
summary: "Lets the player set off a death bomb by clicking the unit carrying it."
see_also: [CanDetonateTimeBomb, IvanBomb.CanDetonateDeathBomb, "system:ivan-bombs"]
when_omitted:
  kind: value
  value: "no"
---

`CanDetonateDeathBomb=yes` does for a [death bomb](/systems/ivan-bombs/#death-bombs) what [`CanDetonateTimeBomb`](/keys/candetonatetimebomb/) does for a time bomb: the player sets it off by clicking the vehicle or soldier carrying it while it is the only object selected, if the player's house planted the bomb. Only a weapon with [`IvanBomb.DeathBomb`](/keys/ivanbomb.deathbomb/) or [`IvanBomb.DeathBombOnAllies`](/keys/ivanbomb.deathbombonallies/) plants death bombs, and such a weapon's [`IvanBomb.CanDetonateDeathBomb`](/keys/ivanbomb.candetonatedeathbomb/) overrides this key.

```ini title="rulesmd.ini"
[CombatDamage]
CanDetonateDeathBomb=yes
```
