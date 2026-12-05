---
key: Deliver.Owner
scope: superweapontype
summary: "Chooses who owns the objects a unit delivery brings in."
see_also: ["system:superweapons"]
when_omitted:
  kind: computed
  note: "Invoker"
---

`invoker` is the firing house. `neutral` and `special` name the house with that name in the game, and `civilian` names the first house whose side is Civilian (Neutral in the stock rules). When no such house exists, the firing house owns the objects.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
Deliver.Owner=neutral
```

See [Unit delivery](/systems/superweapons/#unit-delivery).
