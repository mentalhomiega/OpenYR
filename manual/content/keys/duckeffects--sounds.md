---
key: DuckEffects
scope: sounds
label: Force lowering effects under speech
see_also: [DuckEffects, SoundMix]
when_omitted:
  kind: value
  value: "auto, so the player decides"
---

`DuckEffects=yes` in `[General]` of a sound file turns every player's sound effects down while EVA, a taunt or a unit's reply speaks, and `no` never does, whatever the player's [`DuckEffects`](/keys/duckeffects/#scope-client-settings) option says. Any other value, such as `auto`, and a missing key leave the choice to the player. The player's page gives the levels and times. Either sound file may set it; [SOUNDMD.INI](/formats/sound-ini/) describes how the two files combine.

```ini title="sound01.ini"
[General]
DuckEffects=no
```
