---
key: SuperWeaponSidebar.CenterPCX
summary: "The picture drawn behind each row of each superweapon sidebar column."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: ""
---

SuperWeaponSidebar.CenterPCX is a Phobos key of a side's section in the rules. It names a PCX file, with its extension, that is loaded the way [`CameoPCX`](/keys/cameopcx/) is. The picture is drawn once at the left edge of the column for every cameo in it, at the same row pitch as the cameos, so it repeats down the column. The picture belongs to the local player's side; an empty name or a file that is missing leaves the part out.

```ini title="rulesmd.ini"
[Soviet]
SuperWeaponSidebar.CenterPCX=swsbcenter.pcx
```
