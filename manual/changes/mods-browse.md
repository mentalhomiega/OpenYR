---
title: Mod browser on the Mods page
category: feature
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
credit: [MentalHomiega]
---

The Mods page has a Browse mods view that lists mods from our own mod list, kept in `modlist.ini` beside `content.ini` and fetched again over https when the view opens. Get opens the mod's page in the browser, and the game offers to install the finished zip it finds in the Downloads folder. A `.7z`, `.rar` or `.exe` file is never opened or run.
