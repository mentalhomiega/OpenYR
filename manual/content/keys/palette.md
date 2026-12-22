---
key: Palette
summary: "Names a palette that a structure, and the parachute, grapple and deploying animations of other objects, are drawn through."
see_also: [CustomPalette, AltPalette, ShouldUseCellDrawer, TerrainPalette, Parachute, DeployingAnim]
---

The value is a palette name without an extension, such as `lib`. The game adds the current map's theater suffix and `.pal`, so `lib` reads `libtem.pal` on a temperate map. The name is not case sensitive.

A structure with `Palette=` draws its body, each of its animations that use the [cell drawer](/keys/shouldusecelldrawer/), and its destroy animation through that palette, in its house's colors.

A vehicle, infantryman or aircraft that sets `Palette=` is drawn through that palette, in its house's colors, and so is its [parachute](/keys/parachute/) canopy. A vehicle that sets it also draws its [`DeployingAnim`](/keys/deployinganim/#scope-unittype) through the palette. We draw a giant squid's grapple through the squid's own palette. Their bodies stay in their house's colors.

If the file is not found, the structure and the animations above keep their house colors, and the debug log names the file. We also read the name with `.pal` and no theater suffix when the theater's file is missing; the original game reads only the theater's file.

The palette takes the map's lighting. The [airstrike](/keys/airstrike/) and [Force Shield](/keys/forceshieldcolor/) colors are added to it, on the structure and on its animations, as they are to the house colors.

```ini title="artmd.ini"
[MYSTATUE] ; example BuildingType art section
Palette=lib
```
