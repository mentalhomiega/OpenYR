---
key: RadType
summary: "The kind of radiation the weapon leaves."
see_also: [RadLevel, "system:radiation"]
when_omitted:
  kind: value
  value: "`Radiation`, the keys of `[Radiation]`"
---

`RadType` is a Phobos key. The name is that of a section with the keys of one kind of radiation. The weapon also needs a `RadLevel` above 0.

```ini title="rulesmd.ini"
[MyWeapon] ; example WeaponType
RadType=MyRadiation
```
