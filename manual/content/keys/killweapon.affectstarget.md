---
key: KillWeapon.AffectsTarget
summary: "The kinds of destroyed objects that `KillWeapon` goes off on."
see_also: [KillWeapon, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`all`"
---

`KillWeapon.AffectsTarget` is a Phobos key. The list takes `land`, `water`, `empty`, `infantry`, `units`, `buildings`, `aircraft`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
KillWeapon.AffectsTarget=infantry,units
```
