---
key: ScreenHeight
summary: The height in pixels of the game screen.
see_also: [ScreenWidth, WindowHeight, Fullscreen]
when_omitted:
  kind: computed
  note: A height left out keeps the launch option's height, if any. A height still unset, or written as `-1`, becomes the primary display's desktop height.
---

The game reads this height with [`ScreenWidth`](/keys/screenwidth/) before it opens its window, and renders at the resulting size. That page covers how the pair combines with the launch option, the desktop size and its 640 by 480 fallback, what happens when the renderer cannot start, and how the display options screen uses [the stored size](/keys/screenwidth/#the-stored-size).

A height below 400 or above 16384 counts as left out.

The height is the full height of the game screen. [The sidebar](/systems/sidebar/) runs down the whole of it, and the tactical view takes the height left below a 16-pixel strip across the top.
