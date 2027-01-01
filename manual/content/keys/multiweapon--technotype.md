---
key: MultiWeapon
scope: technotype
summary: "Whether a type picks among the weapons `Weapon1` to `Weapon<WeaponCount>` without having a turret for each."
see_also: ["system:weapon-choice"]
when_omitted:
  kind: value
  value: "no"
---

`MultiWeapon` is a Phobos key.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
MultiWeapon=yes
```
