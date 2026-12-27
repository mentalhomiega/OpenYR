---
key: EffectsOverBuildings
scope: client-settings
label: Whole effects on buildings
summary: Draws an explosion, fire, gas or smoke on a building in full.
see_also: [EffectsOverBuildings]
when_omitted:
  kind: value
  value: "yes"
---

`EffectsOverBuildings=yes` draws an explosion, a fire, a gas cloud or smoke in full when it is on a cell that a building stands on. `EffectsOverBuildings=no` draws it as the original game does: the middle of a building is nearer to the camera than its sides, so an effect on it can end in a straight upright line with a comb-like edge, or be hidden almost whole.

The key is read from the `[Video]` section of `RA2MD.INI`. The Graphics page sets it with the **Whole effects on buildings** switch under Advanced, and a change takes effect on the next frame. A mod can force it with [`[AudioVisual] EffectsOverBuildings`](/keys/effectsoverbuildings/#scope-global-rules).

An effect on a cell behind the building stays hidden by it. An animation with a positive `ZAdjust` in the art file, a flat animation, an animation that belongs to a building's own art, and one attached to a unit keep the depth they have in the original game. Only drawing changes: the game logic is the same.
