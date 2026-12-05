---
key: CustomPalette
scope: particletype
label: Particle palette
when_omitted:
  kind: value
  value: "the particle's own Palette, or the animation palette"
---

A gas, smoke or fire particle with no [`Palette=`](/keys/palette/#scope-particletype) of its own is drawn through the `CustomPalette=` of the art section named like its picture. A mod that gives an animation a palette in the art file therefore gets the same colours when a particle shows that picture. The particle's own `Palette=` in the rules file takes precedence. The file name follows the rules of [`Palette=`](/keys/palette/#scope-particletype).

```ini title="artmd.ini"
[WCCLOUD1] ; picture of a gas particle
CustomPalette=wccloud.pal
```
