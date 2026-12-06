---
title: Add OriginalGameFont to keep the game's own font under a mod
category: feature
release: 0.2.0
targets:
- type: key
  id: OriginalGameFont
  effect: added
credit:
- MentalHomiega
---

[`OriginalGameFont`](/keys/originalgamefont/) keeps the font of Yuri's Revenge when a mod ships a `GAME.FNT` of its own, as Mental Omega does. It is on by default, with an **Original game font** switch on the Graphics settings page that applies at the next start. A mod's `mod.ini` can force it on or off with `OriginalGameFont=` in `[Display]`. Turn it off for a mod whose font has glyphs the original lacks, such as a translation.

