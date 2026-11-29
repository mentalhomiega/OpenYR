---
key: SpyEffect.SabotageDelay
summary: "Frames after a spy gets in before this structure blows up, as if C4 were planted."
see_also: [SpyEffect.Custom, C4Delay, "system:capture"]
when_omitted:
  kind: value
  value: "0, no sabotage"
---

`SpyEffect.SabotageDelay` is an Ares key for a structure with [`SpyEffect.Custom=yes`](/keys/spyeffect.custom/). When an enemy spy gets in, the structure takes a charge as if a C4 had been planted on it, and it is destroyed when the charge goes off this many frames later. A value below 0 uses the C4 timer, [`C4Delay`](/keys/c4delay/) in `[CombatDamage]`, and 0 turns the effect off.

A structure that already carries a charge keeps its timer, and one under the Iron Curtain or being sold takes none, as with C4. No one is credited with the kill.

```ini title="rulesmd.ini"
[GAPOWR] ; a BuildingType
SpyEffect.Custom=yes
SpyEffect.SabotageDelay=150
```
