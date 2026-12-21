# Native loading screen pieces

The loading screens are laid out at 800x600 and enlarged to the screen ([the manual](../manual/content/systems/loading-screens.md)). In the modern menu style, the pieces below are instead drawn at the resolution of the game's frame, so they stay sharp on a large screen. The classic style, and any mod that asks, keeps the original art, enlarged with the layout.

A 3840x2160 screen is drawn as a 1920x1080 frame at the default interface scale of 2, so the layout is 1.8 times its size in the frame, and the frame is doubled to the screen.

## How it is drawn

We draw these pieces in software, without RmlUi, because the loading screen runs on the game's 16-bit surface while a scenario loads. The layout is drawn and enlarged as before (`Present` in `code/loadscreen.cpp`); then `LoadNativeUI::Draw` (`code/loadscreennative.cpp`) paints the native pieces over the enlarged picture.

| File | Holds |
| --- | --- |
| `code/nativecolour.h` | `Colour`, `Hex_Colour`, `Mix`. |
| `code/nativepaint.h/.cpp` | `Painter` (alpha blend with an ordered dither on the 16-bit surface), the Bracket frame (cut corners at the top right and bottom left, a line, a gradient fill, an optional left bar) from a signed distance, and `Draw_Image`, which blends a picture or a line of text. |
| `code/pixelscale.h/.cpp` | `PixelScale::Repeated`, which enlarges the flag pictures by a whole number, and `PixelScale::Enlarged`, which enlarges the lines of game font text. |
| `code/loadscreennative.h/.cpp` | The pieces and their layout, in layout pixels turned into frame pixels. |

Sizes are layout pixels times the layout's scale in the frame, so the pieces keep the layout's positions and proportions. The colours are the three menu tints' (`ui/themes/modern/tint-*.rcss`): the Allied tint for an Allied campaign or country or an observer, Soviet for the others, and Yuri's for a country of the third side.

## The pieces

- Title bar (campaign): a plate in the tint's face colours with a solid accent bar at its left and a rule along its lower edge. The loading message is printed on it in the scheme's colour, 10 layout pixels down as in the original and 16 in, 6 more than the original, to clear the accent bar.
- Progress strip (campaign): the same plate with its rule on top. The track is a cut-corner frame with 24 slots. A slot is lit as far as the progress reaches, with a bright cap at the end of the lit part, and the share is printed as a number beside it in the scheme's colour. Progress shows by length, lit slots and number, so it does not depend on colour.
- Player rows (skirmish and multiplayer): a cut-corner plate, a track of 10 slots in the player's colour, the flag, and the name in the player's colour where the original prints it.
- Flags: see below.

## Text

The text is the game's own font, the one the layout prints the briefing and the country's text in. `Text_Image` in `code/loadscreen.cpp` prints a line with that font at its own size, and `PixelScale::Enlarged` enlarges the line to the layout's scale. The text so has the original letters and size, and any character the game font can print, including one it draws from a system font.

We tried the shipped `Arimo.ttf` first. Its letters are sharper, but a wide modern sans next to the layout's narrow bitmap letters reads as a different screen, so it is no longer used here.

The loading notice over a loading picture (`ui/wait.rml`, the box that names the step) prints in the game font too. `Notice_Font_Ready` in `code/loadprogress.cpp` gives the document engine the font enlarged by `PixelScale::Enlarged` to the exact pixel size the notice prints at, 20dp, as the family `game-smooth`. The engine draws a bitmap strike at another size without smoothing, which is why the strike is made for that size. A notice over a menu or the running game keeps the menus' font.

The notice over a loading screen also takes that screen's tint, Allied, Soviet or Yuri, through `UI_Theme_Force_Tint`, until the load ends. The menus' own tint is drawn at random for each run when the player picked none, so without this the notice's frame could be red on an Allied screen.

## Flags

A flag is the game's own picture, `USAI.PCX` and the others, or the flag file a country names with `File.Flag`, enlarged by the nearest pixel: `PixelScale::Repeated` draws every pixel of it as a square of the same size, with nothing smoothed or blended, so it is the original art, only larger. Magenta pixels stay clear. A mod's flag pictures are enlarged the same way.

The square's side is the whole number nearest the layout's scale in the frame, the smaller of two equally near (`LoadNativeUI::Flag_Times`), and the flag is centred on the place the layout gives it. The largest whole number that fits that place would often leave the flag far too small: a 1920x1080 frame draws the layout 1.8 times as large, where the place is 84 by 42 pixels and a flag at 1 time fills half of it each way. At 2 times it is 94 by 46, 5 pixels wider each side and 2 taller than the place, which stays inside the row's plate and clear of the bar and the name. A 3840x2160 screen at the default interface scale doubles that frame, so every pixel of the flag is 4 by 4 screen pixels. A layout scale of 2.4 gives 2 times as well (94 by 46 in a place of 113 by 55) and 3.6 gives 4 times (188 by 92 in 169 by 83). A flag picture that cannot be read is left to the layout, as before.

The repository holds no flag art. We first drew our own flags from public domain designs and removed them because they did not look like the game's. That also removed the question of their sources' licences.

### How the enlargement was chosen

Compared on the eleven stock flags, 47 by 23 pixels, each a faction emblem beside a flag:

| Method | Result |
| --- | --- |
| Smooth enlargement with the layout (the classic style) | Blurred. |
| **Nearest pixel, by a whole number** | Chosen. True to the art: every pixel a square of the same size, with stepped diagonals as in the original. |
| Scale2x three times, averaged down to the size | Sharp stripe edges, smooth diagonals on the Union Flag and the Cuban triangle, stars and the Iraqi script kept. Shaded art (the observer's eye, Yuri's emblem) stays blocky, since no two neighbouring pixels match. |
| The same with colours within a tolerance counted as equal | Little gain on the emblems, and stray joins at higher tolerances. |
| Real-ESRGAN general x4v3, anime 6B, x4plus | Smoother emblems, but the stars of the American flag smear, red runs into the Union Flag's white and the Iraqi script is lost. Needs the converter and a model for eleven small pictures. |
| Scale2x for flat art, a smooth blend for shaded art | Our first choice. Smooth diagonals and emblems, but it reads as redrawn art, not as the game's flags. |

xBRZ was not compared: the one Python package for it needs a compiler and its source archive lacks headers. hqx's package does not load with the current Pillow. Both blend similar colours as the tolerance variant does.

We first used the last row, and changed to the nearest pixel after seeing both, because it shows the flags as the game does. The text keeps the Scale2x enlargement, since letters at a scale that is not a whole number would come out with uneven strokes.

The enlargement runs in the game, so it needs no converted files, and `scripts/loadscreen_hires.py` does not handle flags.

## Mod keys

A mod turns the flags' enlargement off with `[LoadScreen] NativeFlags=no` and the bars, title and their text with `NativeBars=no` ([mod.ini](../manual/content/formats/mod-ini.md#loading-screen-sides)); the layout then draws them and they are enlarged with it. There is no player setting.

## Checks

`tests/pixelscale` (ctest) checks both enlargements on pictures it makes itself. `pixelscale_test <in.ppm> <width> <height> <out.ppm> [ground]` enlarges a picture the way the text is, with magenta as clear, over the ground colour. The autotests `mission-load-native-*.txt` log `AUTOTEST loadnative`, which lists the style, the tint and the rectangles in the frame, with each row's flag rectangle or `flag=original`, and `notice=` with the tint the loading screen gives the notice.
