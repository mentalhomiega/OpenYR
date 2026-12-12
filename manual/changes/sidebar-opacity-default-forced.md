---
title: Sidebar opacity starts at 40 and a mod can force it
category: feature
release: 0.2.0
targets:
- type: key
  id: SidebarOpacity
  effect: changed
credit:
- MentalHomiega
---

[`SidebarOpacity`](/keys/sidebaropacity/) now starts at 40 percent instead of 80, so the map shows through most of the build panel and the command bar, which now stand in a cut-corner frame. A player who has saved a value keeps it. A mod can force the value for every player with `SidebarOpacity=` in the `[Display]` section of its `mod.ini`.
