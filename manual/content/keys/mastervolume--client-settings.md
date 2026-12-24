---
key: MasterVolume
scope: client-settings
label: Master Volume
summary: The volume of all sound, as a fraction from 0 to 1.
see_also: [Mute, SoundVolume, ScoreVolume, VoiceVolume, UnitVoiceVolume, MovieVolume]
when_omitted:
  kind: value
  value: "1"
---

`MasterVolume=` in the `[Audio]` section of `RA2MD.INI` scales all sound: effects, music, EVA, unit voices and movies. The other volume keys keep their meaning under it. `1`, the default, leaves every level as it is, and `0` is silent. Values outside 0 to 1 are read as the nearer of the two.

The Audio page shows the key as the ten-step **Master Volume** slider.

```ini title="RA2MD.INI"
[Audio]
MasterVolume=0.5
```
