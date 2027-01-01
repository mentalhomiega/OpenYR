---
key: KillWeapon.AffectsHouse
summary: "The owners of destroyed objects that `KillWeapon` goes off on."
see_also: [KillWeapon, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`all`"
---

`KillWeapon.AffectsHouse` is a Phobos key. The list takes `owner`, `allies`, `enemies`, `neutral`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
KillWeapon.AffectsHouse=enemies
```
