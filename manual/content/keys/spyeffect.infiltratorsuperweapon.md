---
key: SpyEffect.InfiltratorSuperWeapon
summary: "The superweapon that the spy's house fires at this structure when the spy enters it."
see_also: [SpyEffect.VictimSuperWeapon]
when_omitted:
  kind: value
  value: "no weapon fires"
---

`SpyEffect.InfiltratorSuperWeapon` is a Phobos key. The key needs `SpyEffect.Custom=yes`. The weapon fires at once, whether or not the house has it, and its charge stays as it is.

```ini title="rulesmd.ini"
[GAPOWR]
SpyEffect.InfiltratorSuperWeapon=MySpecial
SpyEffect.Custom=yes
```
