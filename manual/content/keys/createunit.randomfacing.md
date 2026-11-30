---
key: CreateUnit.RandomFacing
summary: "With yes, the created unit gets a random facing."
when_omitted:
  kind: value
  value: "yes"
---

`CreateUnit.RandomFacing` is a Phobos key. A random facing uses the synced generator. With `no` the unit takes [`CreateUnit.Facing`](/keys/createunit.facing/), or the destroyed vehicle's facing under [`CreateUnit.InheritFacings`](/keys/createunit.inheritfacings/).

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.RandomFacing=no
```
