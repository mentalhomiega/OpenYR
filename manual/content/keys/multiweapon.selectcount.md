---
key: MultiWeapon.SelectCount
summary: "How many of the weapons of a `MultiWeapon=yes` type take part in the choice."
see_also: ["system:weapon-choice"]
when_omitted:
  kind: value
  value: "2"
---

`MultiWeapon.SelectCount` is a Phobos key. The others are left for keys that name a slot.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
MultiWeapon.SelectCount=3
```
