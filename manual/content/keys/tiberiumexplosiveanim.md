---
key: TiberiumExplosiveAnim
summary: "The animation of the blast a destroyed harvester's ore sets off, under Ares rules."
see_also: [TiberiumExplosive, TiberiumExplosiveWarhead]
when_omitted:
  kind: value
  value: "none"
---

`TiberiumExplosiveAnim` in `[CombatDamage]` is an Ares key, used with `TiberiumExplosive=yes` under Ares rules. When a harvester carrying ore or gems is destroyed, this animation plays where it stood, also when [`TiberiumExplosiveWarhead`](/keys/tiberiumexplosivewarhead/) is unset and the blast does no damage. With the map's harvester truce on it does not play.

```ini title="rulesmd.ini"
[CombatDamage]
TiberiumExplosive=yes
TiberiumExplosiveAnim=TWLT070
```
