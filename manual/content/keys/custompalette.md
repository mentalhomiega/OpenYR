---
key: CustomPalette
summary: Names a palette file that an animation, or a projectile showing the same picture, is drawn through.
see_also: [AltPalette, Tiled, ShouldUseCellDrawer, UseNormalLight, Palette]
when_omitted:
  kind: value
  value: "none; the animation is drawn through the shared animation palette"
---

The value is a palette file name with its extension, such as `anim.pal`. The animation's colors come from that file, and the brightness the animation is lit with is unchanged. Three tildes in the name, as in `anim~~~.pal`, are replaced by the current map's theater suffix, so one assignment picks a different file per theater. The file is searched for in the loaded MIX archives and then as a loose file in the folders the game searches, such as a mod's own folder. The name is not case sensitive.

The setting replaces the shared animation palette and takes precedence over [`AltPalette=yes`](/keys/altpalette/). It applies only to an animation that nothing else gives a palette, so these ignore it:

- an animation that is attached to a cell, such as one started by a terrain tile
- an animation with [`IsVeins=yes`](/keys/isveins/#scope-animtype)
- an animation drawn in a player's, an owner's or Tiberium's colors, such as a structure's animation unless it sets [`ShouldUseCellDrawer=no`](/keys/shouldusecelldrawer/)
- a [`Tiled=yes`](/keys/tiled/) animation

If the file is not found, the animation is drawn through its normal palette and one line naming the file is written to the debug log. A projectile whose [`Image=`](/keys/image/) names the animation is drawn through the same palette, which then takes precedence over [`AnimPalette=yes`](/keys/animpalette/) and [`FirersPalette=yes`](/keys/firerspalette/); the image must be in the `[Animations]` list. The projectile's shadow does not change. A particle that shows the same picture ignores the key and draws through its own [`Palette=`](/keys/palette/#scope-particletype).

```ini title="artmd.ini"
[MYFLASH] ; example AnimType
CustomPalette=flash~~~.pal ; flashtem.pal on a temperate map
```
