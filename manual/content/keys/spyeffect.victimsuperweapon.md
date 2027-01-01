---
key: SpyEffect.VictimSuperWeapon
summary: "The superweapon that its owner fires at this structure when a spy enters it."
see_also: [SpyEffect.InfiltratorSuperWeapon]
when_omitted:
  kind: value
  value: "no weapon fires"
---

`SpyEffect.VictimSuperWeapon` is a Phobos key. The key needs `SpyEffect.Custom=yes`. The weapon fires at once, whether or not the house has it, and its charge stays as it is.

```ini title="rulesmd.ini"
[GAPOWR]
SpyEffect.VictimSuperWeapon=MySpecial
SpyEffect.Custom=yes
```
