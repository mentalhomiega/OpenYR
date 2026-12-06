---
key: OriginalGameFont
scope: client-settings
label: Original game font
summary: Draws the game's text with the font Yuri's Revenge ships, even when a mod ships a font of its own.
see_also: [OriginalGameFont]
when_omitted:
  kind: value
  value: "yes"
---

The game draws all of its text, such as mission messages, credits, the power counters, the superweapon timers and the sidebar's cameo labels, with one font file, `GAME.FNT`. A mod may ship a font of its own: Mental Omega's `expandmo97.mix` carries a `GAME.FNT` whose letters differ from the original in 43 of the 95 ASCII shapes and 11 widths.

With `OriginalGameFont=yes`, the default, the game reads `GAME.FNT` from the base game's archives and passes over a mod's archives and folders, so text keeps the original shapes under any mod. With `no`, the game uses the first `GAME.FNT` it finds, which is the mod's when the mod has one. Turn the key off for a mod whose font has letters the original lacks, such as a translation into a language the original font does not cover.

The **Original game font** switch in the Interface group of the Graphics settings page sets the key. The font is read when the game starts, so a change applies at the next start. A mod can force the choice for every player with [`OriginalGameFont`](/formats/mod-ini/#the-display-section) in the `[Display]` section of its `mod.ini`, and the forced choice wins over this key.

```ini title="RA2MD.INI"
[Options]
OriginalGameFont=no
```
