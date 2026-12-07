---
title: Add GlyphFallback to draw missing characters from a system font
category: feature
release: 0.2.0
targets:
- type: key
  id: GlyphFallback
  effect: added
credit:
- MentalHomiega
---

[`GlyphFallback`](/keys/glyphfallback/) draws a character that `GAME.FNT` lacks from a font installed on the computer, so Chinese, Japanese, Korean, Cyrillic, Greek and accented letters show in mission messages, timers, counters and cameo labels instead of as question marks. It is on by default, with a **Glyph fallback** switch on the Graphics settings page that applies at the next start. A mod's `mod.ini` can force it on or off with `GlyphFallback=` in `[Display]`.
