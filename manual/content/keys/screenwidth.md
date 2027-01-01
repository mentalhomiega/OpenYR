---
key: ScreenWidth
summary: The width in pixels of the game screen.
see_also: [ScreenHeight, WindowWidth, Fullscreen]
when_omitted:
  kind: computed
  note: A dimension left out keeps the size given on the command line, if any. A dimension still unset, or written as `-1`, becomes the primary display's desktop size.
---

The game opens its screen at `ScreenWidth` by [`ScreenHeight`](/keys/screenheight/) pixels. It reads both at startup, before the game window exists. After that, only the display options screen changes the size.

Writing `-1` for a dimension makes it the desktop size, even when the launch option gives one. An explicit size for the other dimension stays as written. If the desktop size cannot be read, a dimension that is unset or `-1` becomes 640 or 480 instead.

A width below 640 or above 16384 counts as left out.

A size written in `RA2MD.INI` wins over the [resolution launch option](/using/command-line/resolution/), which fills in only a dimension the file leaves out.

If the renderer cannot start at the chosen size, the game shows a video error and exits.

[The sidebar](/systems/sidebar/) takes 168 pixels of the width, and the tactical view gets the rest.

## The stored size

The game reads both keys again with the rest of the client settings, after the screen is already open. This read does not resize the screen. The size it stores is the mode the display options screen starts from, and the size the game returns to when a new mode is declined there. When the keys are left out, or hold a size outside the range, it is the size the screen runs at.

Choosing a new mode on the display options screen asks for confirmation and then switches to that mode on trial. The game stores the new size only if the player keeps the mode. Declining it, or letting the confirmation time out, switches back to the stored size.

Leaving the options menu, or accepting the game controls dialog, saves the stored size to `RA2MD.INI` with every other client setting. The file therefore has a `ScreenWidth` once either has been used.

:::caution[Do not write -1]
The startup read treats `-1` as a missing width and opens the screen at the desktop width, but the second read stores the `-1` as written. The display options screen then starts with no mode selected. Declining a new mode there leaves the declined mode on screen, because the game cannot switch back to a width of `-1`. The `-1` is also saved back to the file.
:::
