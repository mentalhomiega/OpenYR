# Glyph support

Any language a mod or player uses must show in menus, the sidebar, tooltips,
the lobby and in-game text, never as boxes. This page records what each text
path covers today and how we close the gaps. Both the RmlUi part and the
bitmap-font part are built.

The target scripts are Chinese, Japanese, Korean, Cyrillic, Greek and accented
Latin. Right-to-left scripts (Arabic, Hebrew) come later.

## What each path covers today

| Path | Used for | Source of glyphs | Covers |
|---|---|---|---|
| RmlUi chrome | Menus, dialogs, lobby | `fullfnt` is Windows `arial.ttf`; the shipped `ui/Arimo.ttf` stands in when Arial is missing | Latin, Latin-1 and extended Latin, Cyrillic, Greek |
| Bitmap font | Mission messages, credits and power, timers, cameo labels, sidebar | `GAME.FNT` through `BitFontClass` (`code/init.cpp` `Init_Fonts`, `code/gamefont.cpp`) | ASCII, Latin-1 and many Chinese, Japanese and Korean characters in the stock file, but no Cyrillic or Greek; a mod's file can carry more, as an unofficial Chinese package's did |

A character with no glyph in the RmlUi chrome is drawn as a box or the
replacement glyph. A character with no glyph in `GAME.FNT` is drawn as a question mark when the
glyph fallback is off.

## RmlUi fallback faces (built)

At UI start-up `UI_Load_Fallback_Fonts` (`code/ui/rml/rmlfontfallback.cpp`)
registers system fonts as RmlUi fallback faces. RmlUi asks them for any
character the requested face lacks, for every family, so no document needs a
font change. The loader skips a font the machine does not have and logs one
line per face it loads:

```
UI: msyh.ttc answers for missing Chinese glyphs
```

The faces, in the order they are consulted:

| File | Script |
|---|---|
| `segoeui.ttf` | Cyrillic, Greek, Hebrew, Arabic (letters only, no shaping) |
| `msyh.ttc` (Microsoft YaHei) | Chinese |
| `YuGothR.ttc` (Yu Gothic) | Japanese |
| `malgun.ttf` (Malgun Gothic) | Korean |

A Han character shared by Chinese and Japanese takes the Chinese shape, because
that face is consulted first. A mod cannot yet choose another order.

The fonts are read into memory at start-up, about 47 MB on a machine that has
all four. Loading a script's face the first time a character from it appears
would avoid that cost; we have not built it.

`tests/uishell` renders Chinese, Cyrillic and Greek text through RmlUi's font
engine and checks that no character is drawn as the replacement glyph. The
Chinese check is skipped on a machine without a Chinese system font.

## Bitmap font fallback (built)

`BitFontClass` draws a character that `GAME.FNT` lacks from a system TrueType
font. The setting is `[Options] GlyphFallback` (Graphics > Glyph fallback, on
by default, applies at the next start), and a mod forces it for every player
with `[Display] GlyphFallback=yes` or `no`.

1. `Resolve_Glyph` (`code/glyphfallback.cpp`) takes the font's own glyph when it
   has one, so every character the font has keeps its original shape, with
   or without `OriginalGameFont`.
2. For any other character it asks `GlyphFallbackClass`, which asks
   `TrueTypeGlyphSource` (`code/glyphtruetype.cpp`). The source tries the same
   faces as the UI, in the same order, and draws the first glyph found with
   FreeType at a pixel size two below the font's height, one bit per pixel, in
   a cell as tall as the font. A face's ascent and descent are fitted to the
   cell.
3. The cache holds each glyph by character, so it is drawn once, and also
   remembers a character no face has. The six game fonts share one cache.
4. A glyph with no source, or with the fallback off, is the font's question
   mark. `BitFontClass` measures, wraps and draws a fallback glyph exactly as it
   does a native one, with the same colour remap and shadow.

The faces are opened when the first missing character is drawn, so a game
that never meets one pays nothing. The log shows `Game font: glyph fallback`
at start and `Glyph fallback: <file> answers` for each face that opened.

Strings were already UTF-8 end to end, so no draw call changed. A glyph is
limited to 255 pixels wide.

A mod that ships a `GAME.FNT` with the glyphs it needs wins over the fallback,
because the fallback only answers for a character the font lacks.

`tests/bitfont` checks the lookup and the cache with a table source, and the
TrueType source against Arial and Microsoft YaHei when the machine has them.
`tests/autotest/glyph-fallback.txt` and `glyph-fallback-off.txt` log the origin
of each character of a Chinese, Japanese, Korean, Cyrillic and Greek string.

## Finding fonts on other systems

`UIShellHostClass::System_Font_Path` finds a font by file name; today it looks
only in the Windows fonts folder. A Linux or macOS host would search these
folders for the same names and the equivalents below:

| System | Folders | CJK face to try |
|---|---|---|
| Linux | `/usr/share/fonts`, `/usr/local/share/fonts`, `~/.local/share/fonts` (or ask fontconfig) | Noto Sans CJK, then Droid Sans Fallback |
| macOS | `/System/Library/Fonts`, `/Library/Fonts`, `~/Library/Fonts` | PingFang, Hiragino Sans, Apple SD Gothic Neo |

`UI_Fallback_Faces` would then list candidates per script instead of a single
file name. A mod or player can also ship a font in the UI folder, and that is
the only route that gives the same glyphs on every machine.

## Out of scope

Right-to-left shaping. Arabic letters need joining forms and Arabic and Hebrew
lines need right-to-left layout, which RmlUi's default font engine does not do.
Until we add a shaping engine, those scripts draw as isolated left-to-right
letters.
