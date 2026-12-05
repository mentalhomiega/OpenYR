---
key: CreateUnit.InheritTurretFacings
summary: "The created vehicle's turret faces as the destroyed vehicle's turret did."
when_omitted:
  kind: value
  value: "no"
---

`CreateUnit.InheritTurretFacings` is a Phobos key. It applies to a vehicle with a turret, created by the `DestroyAnim` of a destroyed vehicle that had one.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.InheritTurretFacings=yes
```
