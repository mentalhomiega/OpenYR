# Native loading screen pieces

The loading screens are laid out at 800x600 and enlarged to the screen ([the manual](../manual/content/systems/loading-screens.md)). In the modern menu style, the pieces below are instead drawn at the screen's own resolution, so they are sharp on a 4K screen. The classic style, and any mod that asks, keeps the original art, enlarged.

## How it is drawn

Our own software drawing, no RmlUi: the loading screen runs on the game's 16-bit surface while a scenario loads, where there is no UI document. The layout is drawn and enlarged as before (`Present` in `code/loadscreen.cpp`); then `LoadNativeUI::Draw` (`code/loadscreennative.cpp`) paints the native pieces over the enlarged picture.

| File | Holds |
| --- | --- |
| `code/nativecolour.h` | `Colour`, `Hex_Colour`, `Mix`. |
| `code/nativepaint.h/.cpp` | `Painter` (alpha blend with an ordered dither on the 16-bit surface), the Bracket frame (cut corners at the top right and bottom left, a line, a gradient fill, an optional left bar) from a signed distance, and `TextFace`, FreeType text from the shipped `Arimo.ttf` (the menus' fallback face), anti-aliased. |
| `code/loadscreenflags.h/.cpp` | The flags, from shapes on a 60 by 30 sheet, 4 by 4 samples per pixel. |
| `code/loadscreennative.h/.cpp` | The pieces and their layout, in layout pixels turned into screen pixels. |

Sizes are layout pixels times the screen's scale (3.6 on a 3840x2160 screen), so the pieces keep the layout's positions and proportions. The colours are the three menu tints' (`ui/themes/modern/tint-*.rcss`): the Allied tint for an Allied campaign or country or an observer, Soviet for the others, and Yuri's for a country of the third side.

## The pieces

- **Title bar** (campaign): a plate in the tint's face colours with a solid accent bar at its left and a rule along its lower edge. The loading message is printed on it in the scheme's colour.
- **Progress strip** (campaign): the same plate with its rule on top. The track is a cut-corner frame with 24 slots. A slot is lit as far as the progress reaches, with a bright cap at the end of the lit part, and the share is printed as a number beside it. It reads by length, by lit slots and by number, never by colour alone.
- **Player rows** (skirmish and multiplayer): a cut-corner plate, a track of 10 slots in the player's colour, the flag in a cut-corner frame, and the name in the player's colour.
- **Flags**: see below.

If the face is missing, or lacks a character of the message or a name, the screen keeps the original art, so no text is lost.

## Flags

Each flag is drawn by our own code from its published design. The Yuri and Observer emblems are our own and copy no game art.

| Country | Design drawn | Source on Wikimedia Commons | Notes |
| --- | --- | --- | --- |
| America | 13 stripes, 50 stars in 9 rows | Flag_of_the_United_States.svg | Colours #B22234, #3C3B6E |
| Korea | Taegukgi: disc, four trigrams | Flag_of_South_Korea.svg | Colours #CD2E3A, #0047A0 |
| France | Vertical tricolour | Flag_of_France.svg | #0055A4, #EF4135 |
| Germany | Black, red, gold | Flag_of_Germany.svg | #DD0000, #FFCE00 |
| Great Britain | Union Flag | Flag_of_the_United_Kingdom.svg | The red diagonals are not counter-changed |
| Libya | Plain green | Flag_of_Libya_(1977–2011).svg | The flag in force in the game's time, #239E46 |
| Iraq | Red, white, black, three green stars | Flag_of_Iraq_(1991–2004).svg | The script between the stars is left out |
| Cuba | Five stripes, red triangle, white star | Flag_of_Cuba.svg | #002A8F, #CF142B |
| Russia | White, blue, red | Flag_of_Russia.svg | #0039A6, #D52B1E |
| Yuri | A ring round a Y of three arms, in purple | Our own | |
| Observer | An open eye on a dark field | Our own | |

All eleven are fitted to the stock 47 by 23 flag box, a 2 to 1 sheet, so a flag's proportions differ a little from its country's. We took only the designs and colours, no SVG code. Flag designs are in the public domain, but a maintainer should check the licence note on each Commons file before the sources are quoted in a release.

A flag is native only when the game's own `USAI.PCX` and the others are the ones in `LOCAL.MIX` or `LOCALMD.MIX`, and the country sets no `File.Flag`. A mod that replaces a flag picture, or a country with its own flag file, keeps that art, enlarged. A mod turns the native flags off with `[LoadScreen] NativeFlags=no` and the bars and title with `NativeBars=no` ([mod.ini](../manual/content/formats/mod-ini.md#loading-screen-sides)). There is no player setting.

## Checks

`tests/loadscreenflags` (ctest) checks the colours of every flag. The autotests `mission-load-native-*.txt` log `AUTOTEST loadnative`, which lists the style, the tint and the rectangles at the screen's resolution. Run `loadscreenflags_test <file.ppm>` for a sheet of all the flags.
