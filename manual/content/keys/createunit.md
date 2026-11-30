---
key: CreateUnit
summary: "Turns the animation into this vehicle, soldier or aircraft when it ends."
when_omitted:
  kind: value
  value: "no"
---

`CreateUnit` is a Phobos key. When the animation ends, a unit of this type appears where it stood, in the place of or as well as the soldier [`MakeInfantry`](/keys/makeinfantry/) makes. A structure type is ignored. The house, facing, mission and placement come from the other `CreateUnit.*` keys. The animation holds the soldier spot of its cell while it plays, as a `MakeInfantry` animation does.

Without an owner, or when the owner is defeated, the unit goes to the Civilian side's house; [`CreateUnit.RequireOwner`](/keys/createunit.requireowner/) stops that.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit=APC
```
