---
key: Grinding.Weapon
summary: "The weapon this grinder fires at itself when it destroys a unit."
see_also: [Grinding.Weapon.RequiredCredits]
when_omitted:
  kind: value
  value: "no weapon"
---

`Grinding.Weapon` is a Phobos key. The shot bursts at once at the grinder and belongs to its owner. The weapon fires again only after its `ROF` has passed.

```ini title="rulesmd.ini"
[YAGRND]
Grinding.Weapon=MyGrinderWeapon
```
