---
title: Replace an empty mod.ini when a known mod is installed
category: fix
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit: [FridgeRr, MentalHomiega]
---

Installing Mental Omega or another known mod from a folder or archive with an empty `mod.ini` kept that empty file, so the game started without the mod's rules and archives. A `mod.ini` without a `[Mod]` section is now replaced by the one OpenYR writes.
