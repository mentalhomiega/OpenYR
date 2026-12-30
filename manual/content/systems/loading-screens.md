---
title: Loading screens
summary: "Shows a picture, the mission's or the country's text, and progress bars while a scenario loads."
category: rendering-presentation
keys: []
related:
  - type: format
    id: missionmd-ini
  - type: format
    id: spawn-ini
  - type: key
    id: CD
    scope: campaign
---

A loading screen covers the game from the start of a mission, match or restart until its map is ready. Loading a saved game shows none.

A launch file's [`CustomLoadScreen`](/formats/spawn-ini/#what-a-player-is-shown) replaces every loading screen this page describes, as long as the named picture is found.

The game looks for the screen's files as for any other, and also inside `LOADMD.MIX` and `LOAD.MIX`, which it mounts only while the screen is up. Text is printed in the game font. A string table label the table does not have shows as `MISSING:'<label>'`.

## A wide screen

The screen is laid out on 800 by 600 pixels (640 by 480 on a screen 640 pixels wide) and drawn centred, enlarged to the height of the window. On a window wider than 4:3 that leaves a bar on each side, which the game fills in this order:

1. **A widescreen picture from the mod.** A campaign mission's [`LSWideBkgdName=`](/formats/missionmd-ini/) in MISSIONMD.INI, or a country's [`File.LoadScreenWide=`](/keys/file.loadscreenwide/), names a PNG, JPEG, PCX or SHP picture (a SHP one needs [`LSWideBkgdPal=`](/formats/missionmd-ini/) or [`File.LoadScreenWidePAL=`](/keys/file.loadscreenwidepal/)). A PNG or JPEG picture keeps its 24-bit colour, and every kind is dithered to the screen's 16-bit colour so that a dark gradient shows no bands (a 24-bit PCX picture is read at 16 bits, so a mod with smooth art should use PNG). The picture is enlarged until it covers the whole window, keeping its proportions and cutting what passes the edges, and it is drawn behind the layout. The layout's own picture is replaced by the part of the wide picture beneath it, so the two meet without a seam. The title bar, the strip, the briefing, the country's texts and the player rows keep their places in the 4:3 layout in the middle. A picture of 3840 by 2160 pixels on a window of that size puts the layout's 800 by 520 picture at x 480 to 3360 and y 144 to 2016 of it, so art made around that box lines up. The part of the picture under the layout is drawn at the layout's resolution, so a mod keeps its fine detail to the sides.
2. **A blurred copy of the screen's own picture**, in the modern menu style: the campaign mission's picture or the country's art, enlarged to cover the window, blurred and darkened to half its brightness. The layout stays as it is on top. It is made once while the screen is drawn, from a small copy of the picture, and the [`[LoadScreen]`](/formats/mod-ini/#loading-screen-sides) section of `mod.ini` can turn it off or change its blur and brightness.
3. **Black**, in the classic menu style (the player's menu style setting) and when a mod turns the fill off, as in Yuri's Revenge.

A window narrower than 4:3 gets bars above and below, filled the same way except for the widescreen picture. A 4:3 window, and the 640 by 480 layout on a 640 by 480 window, have no bars and are drawn as before.

## High-resolution pictures

On a screen larger than the layout, the layout's picture area is drawn from a 4x copy of its picture when the user folder has one. The copy is a PNG named after the picture file in lower case, such as `ls800a01.png` for `LS800A01.SHP`, in `HiRes/LoadScreens/` of the user folder. With a mod active, the copy is searched for in a folder of the mod's own name inside it, the last mod first, and `HiRes/LoadScreens/` itself is not searched. A copy has to match the picture area's proportions to within 1 percent (800 by 520 for a campaign mission, 800 by 600 for a match) and be at least as wide.

The copy replaces only the picture area. The text, the darkened boxes behind it, the map preview, the player rows and the progress bars are drawn as before and enlarged over it. The copy is not used when the screen draws the layout less than 1.2 times its size, or when a [widescreen picture](#a-wide-screen) covers the area. A mod's [`[LoadScreen] HiResPictures=no`](/formats/mod-ini/#loading-screen-sides) stops the search. `scripts/loadscreen_hires.py` makes the copies from the player's own game files; `docs/LOADSCREEN_HIRES.md` describes it.

## A campaign mission

A campaign mission shows the picture [MISSIONMD.INI](/formats/missionmd-ini/) names for it, laid out on 800 by 600 pixels:

| Rows | Art | Palette |
| --- | --- | --- |
| The top 40 | Title bar, `TTLBR800.SHP` | `LDSCRN.PAL` |
| The next 520 | The mission's picture, `LS800BkgdName=` | `LS800BkgdPal=` |
| The bottom 40 | Progress strip, `SPLDBRL.SHP` | `SPLDBR.PAL` |

On a screen 640 pixels wide the layout is 640 by 480 instead. Its title bar is `TTLBR640.SHP`, its picture is `LS640BkgdName=` in 400 rows, and its progress strip is `SPLDBRS.SHP`. The 640 by 480 picture is drawn with `LDSCRNA.PAL` when the mission's [Basic] `Player=` house belongs to the first side in the rules `[Sides]` list, and with `LDSCRNS.PAL` for any other side; `LS800BkgdPal=` is not used at that size. A scenario that names no house counts as the first side. Missing title bar or strip art leaves those rows black.

The title bar shows the text `LSLoadMessage=` names, 10 pixels in from the bar's left and top edges. The text `LSLoadBriefing=` names is printed over the picture, with its top-left corner `LS800BriefLocX=` pixels right of and `LS800BriefLocY=` pixels below the picture's top-left corner; the 640 by 480 layout uses `LS640BriefLocX=` and `LS640BriefLocY=`. The briefing breaks onto a new line at each line break in the string, and at the space that keeps a line within 400 pixels. The picture behind the briefing is darkened to about two-fifths of its brightness, in a box reaching 4 pixels beyond the text on every side.

Both texts are printed in the `AlliedLoad` color of the rules `[Colors]` section for a campaign whose [`CD=`](/keys/cd/) is `0`, and in `SovietLoad` for any other value. The stock campaigns all have `CD=2`, so their text is red. A mission launched without a campaign takes the campaign that lists that mission as its `Scenario=`, and uses `AlliedLoad` when no campaign lists it.

In Ares rules, which declare armor types in `[ArmorTypes]`, the mission's map file name, which names its MISSIONMD.INI section, picks the color instead, ignoring case:

| Map file name starts with | Color |
| --- | --- |
| `SOV` | `SovietLoad` |
| `YUR` | `YuriLoad`, or `Purple` when `[Colors]` has no `YuriLoad` |
| `TUT` | `LightGrey` |
| anything else | `AlliedLoad` |

A mission's own `LoadScreenText.Color=` in MISSIONMD.INI overrides either rule when it names a scheme in `[Colors]`; a name that matches no scheme is ignored.

The progress bar is the first frame of `SPLDBR.SHP`, drawn with `SPLDBR.PAL` in the progress strip, starting 172 pixels from its left edge in the 800 by 600 layout and 92 pixels in the 640 by 480 one. It shows as much of its width as the share of the scenario already loaded.

A mission whose loading screen prints a briefing opens without an objectives screen; the briefing is reached from the game options. A mission falls back to the older loading screen, which shows a picture picked for the campaign's side, when MISSIONMD.INI is missing, has no section for it, names no picture for the screen's layout, or names a picture or palette the game cannot find or read. [`CD=`](/keys/cd/) describes how that picture is picked.

## Skirmish and multiplayer

A skirmish or multiplayer match shows a picture for the local player's country, laid out on 800 by 600 pixels, or on 640 by 480 on a screen 640 pixels wide. The country is picked by its place in the rules `[Countries]` list, counted from `0`, not by its name, so reordering the list changes the art a country gets:

| Place | Stock country | Picture | Palette | Flag |
| --- | --- | --- | --- | --- |
| 0 | Americans | `LS800USTATES.SHP` | `MPLSU.PAL` | `USAI.PCX` |
| 1 | Alliance | `LS800KOREA.SHP` | `MPLSK.PAL` | `JAPI.PCX` |
| 2 | French | `LS800FRANCE.SHP` | `MPLSF.PAL` | `FRAI.PCX` |
| 3 | Germans | `LS800GERMANY.SHP` | `MPLSG.PAL` | `GERI.PCX` |
| 4 | British | `LS800UKINGDOM.SHP` | `MPLSUK.PAL` | `GBRI.PCX` |
| 5 | Africans | `LS800LIBYA.SHP` | `MPLSL.PAL` | `DJBI.PCX` |
| 6 | Arabs | `LS800IRAQ.SHP` | `MPLSI.PAL` | `ARBI.PCX` |
| 7 | Confederation | `LS800CUBA.SHP` | `MPLSC.PAL` | `LATI.PCX` |
| 8 | Russians | `LS800RUSSIA.SHP` | `MPLSR.PAL` | `RUSI.PCX` |
| 9 | YuriCountry | `LS800YURI.SHP` | `MPYLS.PAL` | `YRII.PCX` |
| An observer | | `LS800OBS.SHP` | `MPLSOBS.PAL` | `OBSI.PCX` |

The 640 by 480 layout uses the pictures named `LS640` instead of `LS800`. A player whose country is past place 9 and sets no [`File.LoadScreen`](/keys/file.loadscreen/), or whose picture or palette the game cannot find or read, gets the older loading screen, with a picture picked for the player's side.

A country can replace the picture, palette, texts, text color and flag of its place with [`File.LoadScreen`](/keys/file.loadscreen/), [`File.LoadScreenPAL`](/keys/file.loadscreenpal/), [`LoadScreenText.Name`](/keys/loadscreentext.name/), [`LoadScreenText.SpecialName`](/keys/loadscreentext.specialname/), [`LoadScreenText.Brief`](/keys/loadscreentext.brief/), [`LoadScreenText.Color`](/keys/loadscreentext.color/) and [`File.Flag`](/keys/file.flag/). A country with its own picture prints only the texts it sets, and uses the same 800 by 600 picture on a 640 by 480 screen.

A Cooperative match on a map that `COOPCAMPMD.INI` lists shows that co-op campaign's picture instead of the country's. The map matches when one of the names in a campaign's `Map1`, `Map2` and later entries begins the scenario's file name, and the first campaign in `[Campaigns]` order that lists it is used. Its `CampaignLoadScreen` is the picture and its `CampaignLoadScreenPallet` the palette, at either screen width. When either entry is empty, the country's picture is shown. A Cooperative match on the 800 by 600 layout prints the description at y 124 instead of y 158, whichever picture it shows. The text, flags and rows are otherwise laid out as for any match.

The screen prints three texts from the string table over the picture, taken from labels fixed for each place:

| Place | Country name | Special unit | Description |
| --- | --- | --- | --- |
| 0 | `Name:Americans` | `Name:Para` | `LoadBrief:USA` |
| 1 | `Name:Alliance` | `Name:BEAGLE` | `LoadBrief:Korea` |
| 2 | `Name:French` | `Name:GTGCAN` | `LoadBrief:French` |
| 3 | `Name:Germans` | `Name:TNKD` | `LoadBrief:Germans` |
| 4 | `Name:British` | `Name:SNIPE` | `LoadBrief:British` |
| 5 | `Name:Africans` | `Name:DTRUCK` | `LoadBrief:Lybia` |
| 6 | `Name:Arabs` | `Name:DESO` | `LoadBrief:Iraq` |
| 7 | `Name:Confederation` | `Name:TERROR` | `LoadBrief:Cuba` |
| 8 | `Name:Russians` | `Name:TTNK` | `LoadBrief:Russia` |
| 9 | `Name:YuriCountry` | `Name:YURI` | `LoadBrief:YuriCountry` |
| An observer | `Name:Observer` | | |

The country name and the description are printed in `AlliedLoad` for a country of the first side in the rules `[Sides]` list, in `SovietLoad` for any other side, and in `LightGrey` for an observer, unless the country sets `LoadScreenText.Color`. In Ares rules, a country of the third side, Yuri's in Yuri's Revenge, prints in `YuriLoad`, or in `Purple` when `[Colors]` has no `YuriLoad`. The special unit's name is printed in black capitals. The text of `GUI:LoadingEx` is printed in the country name's color. The picture is darkened behind the country name, the description and `GUI:LoadingEx`, as behind a campaign briefing, and the description's box is as wide as its wrapping width.

| Item | 800 by 600 | 640 by 480 |
| --- | --- | --- |
| Country name, right-aligned | Right edge at x 740, y 310 | Right edge at x 585, y 436 |
| Special unit's name | x 20, y 90 | x 16, y 72 |
| Description, wrapped at | x 20, y 158, 398 pixels | x 16, y 126, 318 pixels |
| `GUI:LoadingEx` | x 20, y 300 | x 16, y 235 |
| Map preview box | 216 by 166 at x 499, y 379 | 200 by 200 at x 385, y 270 |
| First player row | x 16, y 321 | x 12, y 256 |

The map preview is the map's `[Preview]` picture, enlarged or reduced to fit the preview box without changing its proportions, centered on a black box. Once the houses have their start positions, the preview's own marks on the first start positions are blacked out, and `MMPB.SHP` marks each house's start position in the house's color. A house that starts away from the numbered start positions gets no mark. A random map, a map without a `[Preview]` section, or a map whose `Size` there is not between 1 and 4096 pixels in each direction shows no preview.

A multiplayer match has a row for each player, and a skirmish one for the local player. From left to right, a row shows a bar in the player's color, the flag of the player's country, and the player's name in the player's color. The bar is the first frame of `PROGBARM.SHP` inside an outline in the player's color, and shows as much of its width as the share of the scenario that player has loaded. Rows follow each other down the screen, each as tall as the tallest of the bar's outline, the `USAI.PCX` flag and a line of text, plus 4 pixels. Magenta pixels of a flag are left out.

Every scenario plays the theme `LOADING` while it loads. A campaign map names another one, or `none`, with [`LoadingTheme=`](/keys/loadingtheme/#scope-scenarios) in its `[Basic]` section. A match plays a theme of its own when the local player's country sets [`LoadingTheme=`](/keys/loadingtheme/#scope-housetype), or the country's side sets [`LoadingTheme=`](/keys/loadingtheme/#scope-side). Without either key the music is not changed. A match's theme starts once the rules have been read, and the match's own music takes over when the map is ready.

## Size on large screens

The layout is drawn in the middle of the screen, enlarged smoothly, every pixel blended with its neighbors, to the largest size that fits at its own proportions: the screen's full height on a screen at least as wide as the layout's 4 to 3. A 1920 by 1080 screen therefore shows an 800 by 600 layout at 1.8 times its size, 1440 by 1080 pixels, a 2560 by 1440 screen at 2.4 times, and a 3840 by 2160 screen at 3.6 times. Black fills the rest of the screen. In the classic menu style the text is part of the picture and is enlarged with it.

## Drawn at the screen's resolution

In the modern menu style, the campaign title bar with its message, the progress strip, and a match's player rows with their bars, flags and names are not enlarged from the layout. They are drawn at the screen's own resolution in the Bracket look of the menus, in the tint of the side (Allied, Soviet or Yuri), at the layout's positions and proportions, so they are sharp on a 4K screen. Their text is the game font's, enlarged with smoothed edges, at the layout's text size. The progress bar is a row of slots, lit as far as the progress reaches, with a bright cap at its end, and a campaign's strip also prints the share as a number, so it reads without colour. A flag is the game's or the mod's own flag picture, enlarged on its own by the whole number nearest the layout's scale, every pixel of it a square of the same size, and centred on its place in the row. The notice that names the loading step prints in the game font over a loading picture. The classic style keeps the original art. A mod can keep it under the modern style with `NativeBars=no` and `NativeFlags=no` in [`[LoadScreen]`](/formats/mod-ini/#loading-screen-sides). See also docs/NATIVE_LOADING_UI.md in the source.
