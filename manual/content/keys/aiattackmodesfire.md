---
key: AIAttackModesFire
summary: Whether a computer house fires super weapons that name the Attack, LowPower or LowPowerAttack targeting mode.
see_also: [TeamRetaliate]
when_omitted:
  kind: value
  value: "no"
---

`AIAttackModesFire` is our own key, read from `[General]`. A super weapon with `SW.AITargeting=Attack`, `LowPower` or `LowPowerAttack` is fired by a computer house only when the key is `yes`. Mental Omega's Psychic Flash uses `Attack`, and in the real game it never activated for a computer house in four long runs, so `no`, the default, matches it.

`AIAttackModesFire=yes` fires `Attack` once a structure of the house was hit in the last minute, `LowPower` while the house is short of power, and `LowPowerAttack` when both hold. A super weapon a player fires through `SW.AutoFire` ignores the key.

```ini title="rulesmd.ini"
[General]
AIAttackModesFire=yes
```
