---
key: Deliver.Buildups
scope: superweapontype
summary: "Whether delivered structures play their construction animation."
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: "yes"
---

With `yes`, a delivered structure builds up. With `no`, it appears complete. Ares dropped the key in version 0.C, and its delivered structures always build up.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
Deliver.Buildups=no
```

See [Unit delivery](/systems/superweapons/#unit-delivery).
