---
title: Start with a screen size or scroll rate that makes no sense
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A `ScreenWidth` below 640, a `ScreenHeight` below 400, a `WindowWidth` or `WindowHeight` below 200 or any of them above 16384 in `RA2MD.INI` is ignored and the size of the desktop is used. Before, such a size stopped the game at the start with a message about the graphics driver or crashed it in the first match. A `ScrollRate` outside 0 to 7 made edge scrolling read past its table of speeds; it is held to that range.
