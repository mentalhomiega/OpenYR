---
key: CameoPalette
summary: The palette file an object's sidebar cameo is drawn with.
see_also: ["system:sidebar", Cameo, AltCameo, SidebarPalette]
when_omitted:
  kind: value
  value: "CAMEO.PAL"
---

`CameoPalette` is an Ares key. It names a palette file, with its extension, that the object's [`Cameo`](/keys/cameo/) and [`AltCameo`](/keys/altcameo/) shapes are drawn with in the sidebar and over a structure that is producing the object, in place of `CAMEO.PAL`. Both cameos use the one palette. The first color of the palette is transparent. The file is found like other game files; a name that cannot be found leaves the cameo on `CAMEO.PAL`. The key is read from the section of the object's [Image ID](/keys/image/), like `Cameo`.

```ini title="artmd.ini"
[MYTANK] ; the Image of a VehicleType
Cameo=MYTANKICON
CameoPalette=mycameo.pal
```
