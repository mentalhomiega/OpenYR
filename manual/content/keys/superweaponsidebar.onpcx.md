---
key: SuperWeaponSidebar.OnPCX
summary: "The picture of the superweapon sidebar's toggle button while the cameos are shown."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: ""
---

SuperWeaponSidebar.OnPCX is a Phobos key of a side's section in the rules. It names a PCX file, with its extension, that is loaded the way [`CameoPCX`](/keys/cameopcx/) is. The picture is the button at the top left of the column area. A click on it hides the cameos, and it then shows [`SuperWeaponSidebar.OffPCX`](/keys/superweaponsidebar.offpcx/). A side that names no picture has no button; the [`ToggleSuperWeaponSidebar`](/commands/togglesuperweaponsidebar/) hotkey still hides the cameos. The picture belongs to the local player's side; an empty name or a file that is missing leaves the part out.

```ini title="rulesmd.ini"
[Soviet]
SuperWeaponSidebar.OnPCX=swsbon.pcx
```
