---
key: SuperWeaponSidebar.TopPCX
summary: "The picture drawn above the first cameo of each superweapon sidebar column."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: ""
---

SuperWeaponSidebar.TopPCX is a Phobos key of a side's section in the rules. It names a PCX file, with its extension, that is loaded the way [`CameoPCX`](/keys/cameopcx/) is. The picture is drawn at the left edge of each column that holds a cameo, directly above its first cameo, and the cameos start below it. The picture belongs to the local player's side; an empty name or a file that is missing leaves the part out.

```ini title="rulesmd.ini"
[Soviet]
SuperWeaponSidebar.TopPCX=swsbtop.pcx
```
