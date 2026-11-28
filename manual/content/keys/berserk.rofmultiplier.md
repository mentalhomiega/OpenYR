---
key: Berserk.ROFMultiplier
summary: "Multiplies the reload time of a berserk object of this type; smaller fires faster."
see_also: [BerserkROFMultiplier, Psychedelic, ROF]
when_omitted:
  kind: inherited
  note: "[CombatDamage] BerserkROFMultiplier."
---

`Berserk.ROFMultiplier` replaces [`BerserkROFMultiplier`](/keys/berserkrofmultiplier/) for this type: while an object of the type is berserk, the delay before its next shot is its weapon's reload time times this value, rounded down to a whole frame. A value below `0` keeps the `[CombatDamage]` value. An Ares key.

```ini title="rulesmd.ini"
[MYTANK] ; a VehicleType
Berserk.ROFMultiplier=1.0
```
