---
key: EffectsOverBuildings
scope: global-rules
label: Force whole effects on buildings on or off from the rules
summary: Draws effects on a building in full, or cut as in the original game, for every player.
see_also: [EffectsOverBuildings]
when_omitted:
  kind: value
  value: "auto, so the player decides"
---

`EffectsOverBuildings=yes` in `[AudioVisual]` draws explosions, fire, gas and smoke on a building in full for every player, `no` cuts them as the original game does, and any other value, such as `auto`, takes back a force that an earlier file set. It wins over [the player's setting](/keys/effectsoverbuildings/#scope-client-settings).

The game reads the key from the rules file, from a mod's rules overlay and from the map, in that order, and the last file that names it decides. The key is not kept in saved games, since only drawing reads it. A loaded game reads it from the same files again.

```ini title="rulesmd.ini"
[AudioVisual]
EffectsOverBuildings=no
```
