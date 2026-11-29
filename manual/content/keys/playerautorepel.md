---
key: PlayerAutoRepel
summary: "With yes, a human player's units pick a civilian that attacks them or an ally as a target."
see_also: [AutoRepel, CivilianEnemy, MultiplayPassive]
when_omitted:
  kind: value
  value: "no"
---

`PlayerAutoRepel` is an Ares key. It does for the units of human players what [`AutoRepel`](/keys/autorepel/) does for those of computer players: a civilian, an object of a [`MultiplayPassive=yes`](/keys/multiplaypassive/) house, whose current target belongs to the player or one of the player's allies becomes a target the player's units pick on their own. The two keys are independent.

```ini title="rulesmd.ini"
[CombatDamage]
PlayerAutoRepel=yes
```
