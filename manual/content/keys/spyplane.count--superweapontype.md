---
key: SpyPlane.Count
scope: superweapontype
summary: "Sets how many aircraft a spy plane weapon sends."
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: "1"
---

Used when [`SpyPlane.Type=`](/keys/spyplane.type/) is set, and in Ares rules, which declare armor types of their own in `[ArmorTypes]`, without it too.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SpyPlane.Count=2
```

See [Spy plane](/systems/superweapons/#spy-plane).
