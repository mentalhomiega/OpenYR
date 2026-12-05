---
key: SidebarPalette
summary: The palette file a superweapon's sidebar cameo is drawn with.
see_also: ["system:superweapons", "system:sidebar", SidebarImage, CameoPalette]
when_omitted:
  kind: value
  value: "CAMEO.PAL"
---

`SidebarPalette` is an Ares key for a superweapon type. It names a palette file, with its extension, that the [`SidebarImage`](/keys/sidebarimage/) shape is drawn with in the sidebar, in place of `CAMEO.PAL`. The first color of the palette is transparent. The file is found like other game files; a name that cannot be found leaves the cameo on `CAMEO.PAL`. A [`SidebarPCX`](/keys/sidebarpcx/) picture ignores it.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SidebarImage=MYSPEC
SidebarPalette=mycameo.pal
```
