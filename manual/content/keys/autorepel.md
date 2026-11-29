---
key: AutoRepel
summary: "With yes, a computer player's units pick a civilian that attacks them or an ally as a target."
see_also: [PlayerAutoRepel, CivilianEnemy, MultiplayPassive, Insignificant]
when_omitted:
  kind: value
  value: "no"
---

`AutoRepel` is an Ares key. Units do not pick civilians as targets on their own: in a multiplayer game no object of a [`MultiplayPassive=yes`](/keys/multiplaypassive/) house is a target unless the game lets players attack neutral units or the type has [`CivilianEnemy=yes`](/keys/civilianenemy/), and in any game an [`Insignificant=yes`](/keys/insignificant/) unit is none. With `AutoRepel=yes`, a computer player's objects make an exception for a civilian, an object of a `MultiplayPassive=yes` house, whose current target belongs to that player or one of its allies. The civilian is then a target like any enemy, so units near an attacked structure help defend it instead of leaving it to retaliate alone. Human players' units keep ignoring civilians unless [`PlayerAutoRepel=yes`](/keys/playerautorepel/).

```ini title="rulesmd.ini"
[CombatDamage]
AutoRepel=yes
```
