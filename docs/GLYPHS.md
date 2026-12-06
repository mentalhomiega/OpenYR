# Glyph support

Any language a mod or player uses must show in menus, the sidebar, tooltips,
the lobby and in-game text, never as boxes. This page records what each text
path covers today and how we close the gaps. The RmlUi part is built; the
bitmap-font part is a design only.

The target scripts are Chinese, Japanese, Korean, Cyrillic, Greek and accented
Latin. Right-to-left scripts (Arabic, Hebrew) come later.

## What each path covers today

| Path | Used for | Source of glyphs | Covers |
|---|---|---|---|
| RmlUi chrome | Menus, dialogs, lobby | `fullfnt` is Windows `arial.ttf`; the shipped `ui/Arimo.ttf` stands in when Arial is missing | Latin, Latin-1 and extended Latin, Cyrillic, Greek |
| Bitmap font | Mission messages, credits and power, timers, cameo labels, sidebar | `GAME.FNT` through `BitFontClass` (`code/init.cpp` `Init_Fonts`, `code/gamefont.cpp`) | ASCII and Latin-1 in the stock file; a mod's file can carry more, as an unofficial Chinese package's did |

A character with no glyph in the RmlUi chrome is drawn as a box or the
replacement glyph. A character with no glyph in `GAME.FNT` is skipped or drawn
blank.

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

## Bitmap font plan (not built)

Missing glyphs in `GAME.FNT` would be drawn from a TrueType fallback into a
glyph cache.

1. `BitFontClass` looks up a character in `GAME.FNT`. Characters it has keep
   their original shapes, so ASCII looks the same as today.
2. For a character it lacks, it renders the glyph with FreeType from the same
   system fallback fonts, at the pixel height of `GAME.FNT`, into an 8-bit
   alpha bitmap.
3. The cache keeps these bitmaps by character, so each is rendered once.
   `BitFontClass` draws a cached glyph with the same colour remap and shadow
   as a native one.
4. The text width and line-break code reads a glyph's width from the cache, so
   Chinese, Japanese and Korean text wraps in the same places on every
   machine that has the fonts.

Text from `GAME.FNT` is stored as single bytes. A character above 255 needs the
string path to carry UTF-8 or UTF-16 first; the string table already holds
UTF-8, so the work is in the draw calls that take `char const *`. This is the
main cost, and the reason this half waits.

A mod that ships a `GAME.FNT` with the glyphs it needs wins over the fallback.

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
