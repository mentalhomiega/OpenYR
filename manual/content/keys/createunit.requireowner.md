---
key: CreateUnit.RequireOwner
summary: "With yes, no unit is created when the animation has no usable owner."
when_omitted:
  kind: value
  value: "no"
---

`CreateUnit.RequireOwner` is a Phobos key. When [`CreateUnit.Owner`](/keys/createunit.owner/) gives no house, or a defeated one, the unit normally goes to the Civilian side's house. With `yes` nothing is created.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.RequireOwner=yes
```
