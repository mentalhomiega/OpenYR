---
key: CreateUnit.InheritFacings
summary: "The created unit faces as the destroyed vehicle did."
when_omitted:
  kind: value
  value: "no"
---

`CreateUnit.InheritFacings` is a Phobos key. It applies when the animation is the [`DestroyAnim`](/keys/destroyanim/) of a destroyed vehicle; the unit then takes that vehicle's body facing. Any other animation uses [`CreateUnit.Facing`](/keys/createunit.facing/).

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.InheritFacings=yes
```
