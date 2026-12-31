---
title: UI files
summary: Holds the RmlUi documents, style sheets, dialog kit and font that draw the game's screens, in a `ui` directory beside the executable.
category: interface-controls
keys: []
related:
  - type: using
    id: game-data
  - type: format
    id: mix
---

The `ui` directory sits beside the executable and holds everything the screens are built from. The build places it where `Language.dll` is written, and the release package carries it.

| File | Role |
| --- | --- |
| `<screen>.rml` | One document per screen, named after it, such as `sound.rml` |
| `<screen>.rcss` | That document's own style sheet |
| `dialog.rml` | The template every document opens inside |
| `kit.rcss` | The dialog kit, which styles the controls |
| `side-<name>.rcss` | Rules every screen takes while that side is the player's, such as `side-gdi.rcss` and `side-nod.rcss` |
| `glow.png` | The glow the template draws around a screen |
| `cursor.png` | The arrow pointer shown over the screens, with its tip at the top-left pixel. [`SystemCursor`](/keys/systemcursor/) replaces it with the Windows pointer |
| `arrow-up.png`, `arrow-down.png` | The arrows the menu styles draw on scroll bars and drop-down lists |
| `credits.ini` | The text of the Credits screen: `[Credits] Sections=` lists the sections to show, in order, and each listed section holds a `Heading=` and its lines. An empty value is a blank line. Edit it to change the names without a rebuild |
| `yrcampaigns.ini` | The Yuri's Revenge missions after the first of each side, for the [campaign list](/systems/campaign-progression/#yuris-revenge-missions) |
| `ra2campaigns.ini` | The Red Alert 2 missions of the [campaign list](/systems/campaign-progression/), read after every other campaign list |
| `ra2rules.ini` | The [rules a Red Alert 2 mission changes](/systems/campaign-progression/#red-alert-2-missions) |
| `themes/<style>/` | The files of each [menu style](#menu-styles) |
| `Arimo.ttf` | The face a font family uses when its own face is missing, with its license in `OFL.txt` |

## The dialog kit

`kit.rcss` styles the controls the way the game's dialogs drew them, and `dialog.rml` is the frame around a screen: the wallpaper, the side bars and the glow. A document names `dialog.rml` as its template, which brings in the kit, and also links its own style sheet. The shipped screen sheets only place their controls; how the controls look comes from the kit.

The pictures, and the dialog font that captions and buttons are drawn in, are the game's interface art, read from its mix files. Where a picture is missing, the control draws a plain fill in its place.

The kit gives every layout size in `dp`, RmlUi's scaled pixel, so a screen grows with the window. The [menu style](#menu-styles) in force sets how large a `dp` is.

A screen opens the way the original dialogs did: it slides out from the middle behind a pair of side bars, with the dialog sound once as it starts. Put `reveal="none"` on a document's `<body>` for a screen that should appear at once instead. The modern style's title menus (Main Menu, Single Player and Movies) always appear at once.

## Menu styles

[`MenuStyle`](/keys/menustyle/) picks one of two folders under `ui/themes`: `modern` or `classic`. The classic screens are hidden until they are reworked and show only with [`DebugMode=yes`](/keys/debugmode/). Each holds its own `dialog.rml`, the frame with the style's background art, and a `theme.rcss` that the frame reads after `kit.rcss`, restyling the controls in Yuri's Revenge's colors. A file in the folder of the style in force replaces the shipped `ui` file of the same name, or a copy in a mix file. A copy of that name in a folder the game searches before `ui`, such as a mod's folder, is used ahead of both.

In the modern style the options open as the tabs of one Settings screen, Game, Display, Graphics, Interface, Audio, Keyboard, Accessibility, the declared pages such as Performance, and Mods, where the classic style opens one combined page, `classicopt.rml`. Each tab is still the document it was (`gamectrl.rml`, `display.rml`, `sound.rml`, `keyboard.rml` and `mods.rml`), so the tab bar lives in the style's `dialog.rml` as the `tabs` element, hidden except on a page of the Settings. The game puts the classes `settings` and `tab-game`, `tab-display`, `tab-audio`, `tab-keyboard` or `tab-mods` on a page's `<body>`, turns its `reveal` off so pages replace each other without a slide, marks the tab of the page on show `active` and the tabs it does not offer `gone`. `theme.rcss` sizes the panel and centers each page's content in it from those classes.

The modern style's screens share one design: a panel with a 3dp accent edge at its left, a caption in the muted color over a 1dp rule as the screen or section heading, and 40dp buttons. A button with the `big` class is 40dp tall and one with `mid` is 32dp. The `primary` class marks the button that confirms the screen, which has an accent border and a thick left edge. A list row shows the picked row with an accent edge at its left, and a checked check box shows a tick, so neither state relies on color alone. The rules for the Settings pages are scoped to the `page-settings` class, the Mods page to `page-mods`, and the small dialogs (Play Movies, Load, Save, Delete, display-mode confirmation and message boxes) to `dlg` and a class for the screen. All of them live in the modern `theme.rcss`, so the classic style keeps its look. On the Display page the resolution list stays in the document, and the modern style hides it in favor of a drop-down bound to the same choice.

The classic Options page follows Yuri's Revenge's own Options dialog (dialog 213 in `gamemd.exe`): Display Options with the **Detail level** slider and the resolution list, Game Options with difficulty, UI Options with the tooltips, movement and target lines, and show units behind buildings switches and the scroll rate slider, and Audio Options with the music, sound, EVA, unit voice and movie volumes. Its labels come from the string table where the page reads an entry for them, and English text otherwise. Each control stands where the dialog puts it, converted to the 800 by 600 stage at 1.5 across and 1.626 down. The Keyboard and Mods buttons sit in the right-hand column, and a More Options panel in the same column holds the settings the original dialog does not offer, such as edge scrolling, scroll coasting, stretched movies, the Windows pointer, the UI scale and the style switch. OK applies the page. Cancel and Escape apply nothing and put back any volume that was moved. Keyboard and Mods apply the page first, open their screen and then reopen the page. Over a game in progress the classic style keeps its separate screens.

The two styles lay a screen out for different sizes: `modern` for 1280 by 720 and `classic` for 800 by 600. One `dp` is the window's size divided by that size, taking whichever of width and height gives the smaller result.

## How a file is found

A document names every file it uses by bare file name, and the game adds the `ui` directory to its search folders at startup. Those names then resolve in [the order the game searches](/formats/opents-ini/#the-order-files-are-searched-for-in): a loose copy found earlier in that order wins, and a copy inside a mix archive is used only where no loose file of that name exists. To replace a shipped document, style sheet or picture, put a file of the same name in a folder the game reaches first.

If a document, style sheet or font fails to load, the game logs the file name, the screen does not open, and the game carries on as though the player had closed it without choosing.

Outside a match the game mounts the no-side archives. When a scenario is read or a saved game loads, it replaces them with the archives of the player's side, and it mounts the no-side archives again when the match ends and the menus return. [MIX archives](/formats/mix/#theater-side-and-speech-archives) names both sets. After each change the game reads the pictures and the dialog font again: a screen opened after it uses the copies the mounted archives supply, and a screen already on show keeps what it was built with. These archives are searched after every loose file and every archive mounted at startup, so their copy of a name is used only when none of those holds it. They cannot replace a shipped document or style sheet.

To give each side its own version of a picture or font, put a copy in each side's `SIDEC<nn>.MIX` or `SIDENC<nn>.MIX`, and a neutral copy for the menus in `SIDEC00.MIX` or `SIDENC00.MIX`. Keep the name out of the `ui` directory and the archives mounted at startup; a copy there is used everywhere instead.

## Side style sheets

While a side is the player's, every screen also takes the rules in `side-<name>.rcss`, where `<name>` is the side's name from `[Sides]` in lower case. The sheet is applied after the screen's own style sheets, so its rule wins over a shipped rule with an equally specific selector. A side with no such file keeps the shipped look. The game ships `side-gdi.rcss` and `side-nod.rcss`, which color the text of the classic style's briefing page green and red.

The player's side is set when a scenario is read or a saved game loads. It is cleared when the match ends and the menus return, so no side sheet applies in the menus. The menu battle that runs behind the title menus is played as a side too, but it is no match, so the menus over it take no side sheet either.

The sheet is found like any other file here, so a side's own archive can carry it. A rule in it reaches every screen with a matching element. To limit a rule to one screen, begin its selector with that screen's body, such as `body[data-model="restate"] .line.ink { color: #fc1c1c; }`.

## The Credits screen

The modern main menu has a Credits entry beside Options; the classic menu style lists Credits under Movies & Credits. Its Original Credits button plays the [game's own credit roll](/systems/movies-and-credits/#original-credits). The screen is `credits.rml`, a scrolling list that reads its text from `credits.ini`, so a build can change the names it thanks without a rebuild. The list scrolls with the mouse wheel, the scroll bar, and the arrow, Page Up, Page Down, Home and End keys. A list in any document gets that key behavior, instead of picking rows, when it has the class `scroll`.

## The briefing window

The modern menu style shows a mission's briefing in `briefing.rml`, a window over the mission, and before the mission starts when the mission opens with its written briefing. The classic menu style shows it on `restate.rml`, a page of its own in the side's color. A mod that restyles the briefing for both menu styles replaces both style sheets, `briefing.rcss` and `restate.rcss`.

## Strings

Write `[[TXT_NAME]]` in a document for an engine string, using an identifier name that `code/language/language.h` defines, such as `[[TXT_CANCEL]]`. The game substitutes the string as it lays the text out. An unknown name is left as typed, so the mistake shows on screen, and the debug log names it.

## Which screens are documents

These screens are documents:

- the [classic main menu](/systems/developer-mode/#the-main-menu-code-recognizer), the menus under it, the version screen and the Credits screen
- the campaign and multiplayer choosers
- the options menu, with its sound, display, game control, keyboard and mods screens
- the skirmish setup, the map chooser and the random map generator
- the network lobbies
- the load, save and delete lists
- the in-game options, the abort question and the mission briefing
- the out-of-sync screen and the [reconnect dialog](/systems/reconnect-dialog/)
- the message boxes, and the notices shown while a game saves or loads

The score screens, the graphical main menu, the campaign map and the sidebar are drawn by the game's older systems and are not documents. The crash report remains a Windows dialog.
