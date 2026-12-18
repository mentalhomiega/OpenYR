---
key: MenuStyle
scope: client-settings
label: Menu style
when_omitted:
  kind: value
  value: Modern
---

`MenuStyle=` chooses how the menus look. It accepts two names, in any capitalization:

| Value | Result |
| --- | --- |
| `Modern` | Yuri's Revenge's title art fills the screen. The title screen menus and the options menu stand in a panel on the left, other screens are centered panels in Yuri's purple, and the text is in a smooth face |
| `Classic` | Yuri's Revenge's own 800 by 600 menu screen, with the title screen menus' buttons in the column down its right-hand side where Yuri's Revenge placed them |

Both styles scale with the window. `Modern` is laid out for 1280 by 720, so it is drawn one and a half times as large at 1920 by 1080 and three times as large at 3840 by 2160. `Classic` is laid out for 800 by 600 and is centered, with black bars at the sides on a wide screen.

The classic screens are hidden until they are reworked. `Classic` counts only when [`DebugMode=yes`](/keys/debugmode/) is set too. Without it, and for any other name, the game uses `Modern` and writes that back to `RA2MD.INI`.

In `Modern`, New Campaign opens one browser that lists every campaign mission, grouped by Yuri's Revenge and Red Alert 2 and by side. `Classic` keeps the campaign list and its Mission Select screen. The browser remembers the mission last selected in `[Options] LastMission=`.

The Settings screen of the modern style does not offer this choice. The classic options page has a "Classic menu art" switch that returns to the modern menus.

The files each style draws with are in the [UI files](/systems/ui-files/#menu-styles).
