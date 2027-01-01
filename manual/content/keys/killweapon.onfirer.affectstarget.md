---
key: KillWeapon.OnFirer.AffectsTarget
summary: "The kinds of destroyed objects that `KillWeapon.OnFirer` answers."
see_also: [KillWeapon.OnFirer, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`all`"
---

`KillWeapon.OnFirer.AffectsTarget` is a Phobos key. The list takes `land`, `water`, `empty`, `infantry`, `units`, `buildings`, `aircraft`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
KillWeapon.OnFirer.AffectsTarget=infantry,units
```
