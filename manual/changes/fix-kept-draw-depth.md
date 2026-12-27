---
title: Fix one picture with effects at the wrong depth after a full redraw
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

With GPU rendering, the first picture after a redraw of the whole view, such as after a menu closes, could show an explosion through a building in front of it, or hide one that should show. It is drawn at its right depth now.
