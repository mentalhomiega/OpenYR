---
key: GlyphFallback
scope: client-settings
label: Glyph fallback
summary: Draws characters the game font lacks from a font installed on the computer.
see_also: [GlyphFallback, OriginalGameFont]
when_omitted:
  kind: value
  value: "yes"
---

The game's text font, `GAME.FNT`, holds the letters of its own languages. A character it lacks, such as a Chinese character in a mod's translated text, is drawn as a question mark.

With `GlyphFallback=yes`, the default, the game draws such a character from the first installed font that has it: Segoe UI for Cyrillic and Greek, then Microsoft YaHei for Chinese, Yu Gothic for Japanese and Malgun Gothic for Korean. These are the fonts of the Windows fonts folder, and a computer without one skips it. The character is drawn at the height of the game font in the same colour and with the same shadow as the font's own letters, and takes its width from the installed font. A character that no installed font has is a question mark. Right-to-left scripts such as Arabic and Hebrew are drawn as separate letters in left-to-right order.

A character the game font has keeps its own shape, whatever this key says, so the setting has no effect on Latin text. With `no`, every missing character is a question mark.

The **Glyph fallback** switch in the Interface group of the Graphics settings page sets the key. The font is set up when the game starts, so a change applies at the next start. A mod can force the choice for every player with [`GlyphFallback`](/formats/mod-ini/#the-display-section) in the `[Display]` section of its `mod.ini`, and the forced choice wins over this key.

```ini title="RA2MD.INI"
[Options]
GlyphFallback=no
```
