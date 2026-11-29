---
key: SuperWeaponSidebar.OffPCX
summary: "The picture of the superweapon sidebar's toggle button while the cameos are hidden."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: ""
---

SuperWeaponSidebar.OffPCX is a Phobos key of a side's section in the rules. It names a PCX file, with its extension, that is loaded the way [`CameoPCX`](/keys/cameopcx/) is. The picture takes the place of [`SuperWeaponSidebar.OnPCX`](/keys/superweaponsidebar.onpcx/) while the cameos are hidden, and a click on it shows them again. A side that names no picture shows no button while the cameos are hidden, so the cameos can then be shown again only with the toggle hotkey. The picture belongs to the local player's side; an empty name or a file that is missing leaves the part out.

```ini title="rulesmd.ini"
[Soviet]
SuperWeaponSidebar.OffPCX=swsboff.pcx
```
