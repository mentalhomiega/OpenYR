---
key: Shrapnel.AffectsGround
scope: bullettype
summary: "With yes, this projectile throws its shrapnel when it hits a cell with no object on it."
see_also: [ShrapnelWeapon, ShrapnelCount]
when_omitted:
  kind: value
  value: "the [CombatDamage] value"
---

`Shrapnel.AffectsGround` is a Phobos key. With `yes`, a projectile that hits a cell with no object on it throws its [`ShrapnelWeapon`](/keys/shrapnelweapon/) as it would at an object, searching the cells around the impact for enemies and sending the rest of the pieces at random cells. The stock game throws no shrapnel there.

When the projectile leaves the key out, the [`[CombatDamage]` value](/keys/shrapnel.affectsground/#scope-global-rules) applies.
