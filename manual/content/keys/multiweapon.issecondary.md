---
key: MultiWeapon.IsSecondary
summary: "The slots that count as second weapons, for the sequences of a soldier and for keys about the secondary weapon."
see_also: ["system:weapon-choice"]
when_omitted:
  kind: value
  value: "every slot but the first"
---

`MultiWeapon.IsSecondary` is a Phobos key.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
MultiWeapon.IsSecondary=2
```
