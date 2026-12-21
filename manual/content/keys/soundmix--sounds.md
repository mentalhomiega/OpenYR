---
key: SoundMix
scope: sounds
label: Force the sound mix
see_also: [SoundMix, DuckEffects, Channels]
when_omitted:
  kind: value
  value: "none, so the player decides"
---

`SoundMix=Modern` in `[General]` of a sound file mixes every player's sound the modern way, and `SoundMix=Classic` the way the original engine did, whatever the player's [`SoundMix`](/keys/soundmix/#scope-client-settings) option says. Any other value, and a missing key, leave the choice to the player. The player's page describes the two mixes. Either sound file may set it; [SOUNDMD.INI](/formats/sound-ini/) describes how the two files combine.

A mod sets `Classic` when its sounds were balanced for the original mix, such as a mod that relies on a small [`Channels=`](/keys/channels/) to keep a battle sparse. The mix changes only what each player hears, never the game.

```ini title="sound01.ini"
[General]
SoundMix=Classic
```
