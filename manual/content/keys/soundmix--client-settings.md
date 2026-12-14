---
key: SoundMix
scope: client-settings
label: Modern sound mix
see_also: [SoundMix, DuckEffects, Channels]
when_omitted:
  kind: value
  value: "Modern"
---

`SoundMix=` in the `[Audio]` section of `RA2MD.INI` picks how the game mixes its sounds. `Modern`, the default, keeps a busy battle from distorting and keeps sound effects from cutting unit replies. `Classic` mixes as the original engine did. Another value reads as `Modern`.

| | `Modern` | `Classic` |
| --- | --- | --- |
| Sound effects playing at once | 48 | [`Channels=`](/keys/channels/), 16 when the sound files do not set it |
| Unit voices | 12 voices of their own, which a sound effect cannot take | Counted with the sound effects, so an explosion can take a reply's voice or keep it from starting |
| Loud moments | A limiter turns the whole mix down smoothly so it stays under -1 dBFS | Peaks above 0.9 of full scale are bent toward full scale, which distorts them |

The limiter acts only while the mix would pass its ceiling, reaches its lowest gain within 1.3 ms of a peak and recovers over about 0.2 s. It delays all sound by 1.3 ms. A mod can choose the mix for every player with [`SoundMix=`](/keys/soundmix/#scope-sounds) in its sound file, and that choice wins over this key.

The Debug tab of the settings (shown only while [Debug mode](/keys/debugmode/) is on) shows the setting as the **Modern sound mix** switch. The mix changes only what the local player hears, never the game.

```ini title="RA2MD.INI"
[Audio]
SoundMix=Classic
```
