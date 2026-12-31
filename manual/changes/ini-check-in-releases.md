---
title: Check rules, art and map files in released builds
category: fix
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

Released builds check the rules, the art, the overlays of mods and each map for keys the engine does not read and values it cannot parse, and list them in the debug log as `INI check:` lines. The key catalog of the check was missing from the releases, and the log claimed "0 findings" for every file. Without the catalog, the log says once for each file that it was not checked.
