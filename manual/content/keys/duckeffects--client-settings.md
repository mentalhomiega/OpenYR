---
key: DuckEffects
scope: client-settings
label: Lower effects under speech
see_also: [DuckEffects, SoundMix]
when_omitted:
  kind: value
  value: "yes"
---

`DuckEffects=yes` in the `[Audio]` section of `RA2MD.INI` turns the sound effects down by about 4 dB while EVA or a taunt speaks, or while a unit answers the player, such as a reply to a selection or an order. The effects go down over 0.1 s and come back over 0.5 s after the last such line ends. Music, speech and unit voices keep their level. A unit voice played at a place on the map, such as a death cry, does not lower the effects. `no` leaves the effects at their level. It is on by default.

The radar's movies lower the effects as well; while both apply, the two reductions multiply. A mod can set the choice for every player with [`DuckEffects=`](/keys/duckeffects/#scope-sounds) in its sound file, and that choice wins over this key.

The Audio page shows the setting as the **Lower effects under speech** switch. It changes only what the local player hears, never the game.

```ini title="RA2MD.INI"
[Audio]
DuckEffects=no
```
