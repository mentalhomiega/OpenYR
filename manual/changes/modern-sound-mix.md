---
title: Add a modern sound mix
category: feature
release: 0.2.0
targets:
- type: key
  id: SoundMix
  effect: added
- type: key
  id: DuckEffects
  effect: added
credit:
- MentalHomiega
---

A large battle no longer distorts the sound or cuts unit replies short. The modern mix, on by default, plays up to 48 sound effects at once, gives unit voices 12 voices that effects cannot take, and runs a limiter on the whole mix in place of bending its peaks. Effects are also turned down a little while EVA or a unit's reply speaks. A player chooses with `SoundMix=` and `DuckEffects=` in `[Audio]`, or the **Modern sound mix** and **Lower effects under speech** switches; a mod sets either for every player in `[General]` of its sound file. `SoundMix=Classic` mixes as before. The mix changes only what each player hears, never the game.
