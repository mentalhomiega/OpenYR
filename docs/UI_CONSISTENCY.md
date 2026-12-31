# Interface consistency

The rules below apply to every menu, settings page, lobby and dialog. The modern style follows all of them. The classic style follows the ones marked classic and otherwise keeps the original Red Alert 2 screens.

## Tokens

`ui/kit.rcss` defines the shared sizes on `body`. A screen reads them with `var(--name)`, so a theme or a mod changes every screen by overriding the token in a `body` rule of its own `theme.rcss`. The colours are the `--t-` variables of the tint files.

| Token | Value | Use |
| --- | --- | --- |
| `--font-small`, `--font-body`, `--font-head` | 12, 14, 16 dp | hints and column headings, text and labels, panel titles and big buttons |
| `--gap-1` to `--gap-5` | 4, 8, 12, 16, 24 dp | spacing between controls, between buttons of a pair, between sections |
| `--row-form`, `--row-list`, `--row-setting` | 28, 26, 44 dp | a form row, a list row, a row of a settings page |
| `--btn-big`, `--btn-mid`, `--btn-small` | 40, 32, 26 dp | footer and primary buttons, buttons inside a panel, buttons inside a row |
| `--btn-pair-w`, `--btn-wide-w` | 136, 180 dp | the buttons of a confirm pair, a button with a long name such as Reset to defaults |
| `--radius-btn`, `--radius-field`, `--radius-panel` | 3, 4, 6 dp | buttons, framed fields, panels |
| `--edge-focus` | 2 dp | the keyboard focus edge of a button |

## Rules

1. Font sizes. Text is 12, 14 or 16 dp. 16 dp is for panel titles, section headings and big buttons, 14 dp for everything else, 12 dp for hints, column headings and swatch names. No other size is used in the modern style.
2. Buttons. A footer or primary button is `big` (40 dp), a button inside a panel is `mid` (32 dp), a button inside a row is 26 dp. A confirm pair has two buttons of 136 dp.
3. Pairs. The dismiss button stands left of the confirm button, at the lower right of its panel. The confirm button is the primary one: a thick left edge and an accent border, so it reads without its colour. Every primary button has this one look. The classic style keeps the original order, OK before Cancel (classic).
4. Wording. The dismiss button reads Cancel when a confirm button stands beside it, Back when it does not. The confirm button reads OK, or Start where it starts a game. The map button reads Change Map on every lobby, in both styles. The map picker's own title is Select Map.
5. Captions. A caption has no colon in the modern style. The text keeps it in a `colon` span, which the modern style hides and the classic style shows, as the original screens spell their labels (classic).
6. Disabled. A disabled control is flat, with no gradient, no accent edge and dim text. It never relies on its colour alone.
7. Focus. A button the keyboard has reached gets a thicker edge, and a check box label an underline, besides the brighter text.
8. Panels. A panel has a 1 dp edge, a 6 dp corner and a 16 dp title over a rule.
9. Reading text. A long text, such as a mission briefing, is body text: 14 dp on a 21 dp line (`--font-body`), in a box with a 20 dp side margin and a 12 dp top margin, split into paragraphs that stand `--gap-3` (12 dp) apart. The line breaks inside a paragraph stay, so an objective list stays a list. The briefing window, which shows nothing but the text, prints it at 16 dp on a 24 dp line. The text goes in one element per paragraph (the mission browser's `.para`), never in one block of blank lines.
10. Raw identifiers. A map file name (`ALL01UMD.MAP`), a campaign key or any other identifier the game reads is not shown to a player. It shows only in debug mode (`DebugMode`), and a message that would name one says the thing without its name otherwise. The mission browser's map line (`#mapname`) and the "map is not in the game files" reason follow this.
11. Groups. A list of many items is grouped, with a header that cannot be picked and that the arrow keys pass over. A mod gives its groups as data (`INI\MissionGroups.ini`, [the manual](../manual/content/formats/mod-ini.md)), not in code. The mission browser shows the missions by faction and act where the mod says so, and the epilogues, which are not missions, in the Movies list.

12. Lobby tips. The skirmish lobby and the LAN and CnCNet rooms share one screen (`ui/room.rml`), which keeps one `#lobbytip` line under the chat. It shows the `desc` of the control under the pointer or the keyboard focus (`Describe_Setting`, `code/ui/rml/rmlview.cpp`) and is empty, at the same height, over a control with none. A mod's option shows its `ToolTip`; our own options carry short texts in `code/ui/screens/room/uiroom.cpp`. While the options window is open the same text also stands beside its buttons (`#description`). A row a game mode forces carries a padlock (`.lock`, drawn from `ui/glyphs.png`, made by `tools/uitheme/make_glyphs.py`) and its tip begins "Set by <mode>.". The sheet `ui/lobbyextras.rcss` holds the tip line, padlock, start pin and game list glyph styles so the theme files stay untouched. Pins and glyphs never rely on colour: a free pin is a hollow disc and a taken one a square with a thick edge, and each game list glyph is a shape with a tip.

## The Bracket theme

The modern style draws every panel, inner box and button in the "Bracket" look: cut-corner frames in the faction's colour round dark tinted fills. The in-game build panel and command bar use the same frame ([INGAME_UI.md](INGAME_UI.md#the-look-of-the-panels)), so the menus and the game match. The classic style is unchanged.

| File | What it holds |
| --- | --- |
| `ui/themes/modern/tint-allied.rcss`, `tint-soviet.rcss`, `tint-yuri.rcss` | The colours of each tint, as 39 `--t-` variables. The Soviet tint is a true red (`#f32112` for the accent), not a salmon. |
| `ui/themes/modern/frames.rcss` | The shapes, read after `theme.rcss` and the tints: the sprite boxes of `pframes.png`, the panel, inner box and button frames, the headings and the primary button. Every size is a token above and every colour a `--t-` variable. |
| `ui/pframes.png` | The frame sprites, grey on transparency, so `image-color` gives each the faction's colour. Our own drawing: `tools/uitheme/make_frames.py` draws it and prints the boxes `frames.rcss` and `hud.rcss` declare. |
| `ui/hudlook.rcss`, `ui/hudframes.png` | The look of the parts inside the in-game panels: the readout chips with the frame's cut corners, the cameo slots and the radar's frame. `tools/uitheme/make_hud_look.py` writes both ([INGAME_UI.md](INGAME_UI.md#the-look-of-the-panels)). |
| `tools/uitheme/make_tokens.py` | Writes the three tint sheets and `code/ui/uitinttable.inc`, the same recipe for the tints a mod adds, from one hue per faction. |

The rules of the look, which the screens follow:

- Panels stand in the large cut-corner frame; the boxes inside a panel (the lobby's player list, switches and settings, the mission briefing) in a quieter frame of the same shape.
- Headings are small tracked capitals in the caption colour, over a rule. The text in the file keeps its case; `text-transform` capitalises it, so a mod that wants mixed case overrides one rule.
- Buttons have the small frame. The one under the pointer takes the bright accent, the pressed one a darker fill, and a disabled one is flat grey with a dim frame, so no state relies on colour alone.
- The confirming button (`primary`) is brighter and bold, and has a solid bar at its left, so it reads without its colour.
- Focus keeps the thicker edge of rule 7, which the frame sprites do not replace.
- In-game numbers follow rule 1: the credits and power readouts of the build panel print in the menus' face at 14 frame pixels, semi-bold, with digits of one width.

### One place for mods

A mod recolours the menus by replacing the tint sheets, or changes the whole look by replacing `frames.rcss` (and `pframes.png`). It adds a tint with an accent colour in its `mod.ini` instead, and the game derives the colours; see [the manual](../manual/content/formats/mod-ini.md). The tint list is data: the game's three and the tints the mods in force add (`UI_Theme_Tint_Count`, `UI_Theme_Tint_Info` in `code/ui/uitheme.h`). A mod's tint sets its `--t-` variables on each document, over the sheets' defaults, and shows its logo on the title menu. The Menu theme setting is saved by the tint's name; a name no tint has, such as the tint of a mod no longer in force, is treated as Random without losing the saved value. `tests/autotest/menu-tint-mod.txt` and its mod folder test it.

A mod can also give the menus a whole theme with `[MenuTheme]` in its `mod.ini`: colours (accent, text, alternate text, panel, disabled), a logo, the menu music, button and panel pictures, sounds, a font, and optionally a background and title art that replace the menu battle. The shell lays it over each document as the `mod-theme` class, the `--t-` variables it sets and one generated style sheet (`UI_Mod_Theme_Tokens` and `UI_Mod_Theme_Style` in `code/ui/uimodtheme.h`). The layout and the Bracket frames stay; only a button or panel picture replaces a frame. The mod's `Force=` decides whether it applies. The Classic style ignores the theme except for the logo, which `UI_Mod_Theme_Logo` hands to the shell to draw in place of title art that has none (`classic-title-logo-mo.txt`). The tests are `menu-theme-mod.txt`, `menu-theme-missing.txt`, `menu-theme-forced-on.txt`, `menu-theme-forced-off.txt` and `menu-theme-old-setting.txt`.

The side style sheets (`side-gdi.rcss` and the others) never reach the menus: while the menu battle runs the shell applies none, since the battle is a scenario played as a side but no match (`ui-side-sheet-menu.txt`).

## What the checks read

`ui audit` lists the font size, size and colours of every control of a screen, and `ui samesize` and `ui order` keep the confirm pair of a screen in one size and one order. [AUTOTEST.md](AUTOTEST.md) describes the steps.
