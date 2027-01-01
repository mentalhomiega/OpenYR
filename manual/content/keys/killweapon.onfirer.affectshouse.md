---
key: KillWeapon.OnFirer.AffectsHouse
summary: "The owners of destroyed objects that `KillWeapon.OnFirer` answers."
see_also: [KillWeapon.OnFirer, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`all`"
---

`KillWeapon.OnFirer.AffectsHouse` is a Phobos key. The list takes `owner`, `allies`, `enemies`, `neutral`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
KillWeapon.OnFirer.AffectsHouse=enemies
```
