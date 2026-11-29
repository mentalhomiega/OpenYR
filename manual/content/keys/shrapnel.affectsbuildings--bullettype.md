---
key: Shrapnel.AffectsBuildings
scope: bullettype
summary: "With yes, this projectile throws its shrapnel when it hits a structure."
see_also: [ShrapnelWeapon, ShrapnelCount]
when_omitted:
  kind: value
  value: "the [CombatDamage] value"
---

`Shrapnel.AffectsBuildings` is a Phobos key. With `yes`, a projectile that hits a cell holding a structure throws its [`ShrapnelWeapon`](/keys/shrapnelweapon/) as it would at another object. The structure it hit gets no piece, even where it covers the cells the search looks at. The stock game throws no shrapnel there.

When the projectile leaves the key out, the [`[CombatDamage]` value](/keys/shrapnel.affectsbuildings/#scope-global-rules) applies.
