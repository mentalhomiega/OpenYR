---
title: Move and restyle the in-game interface from a mod folder
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

A mod can name a HUD layout file with `Hud=` under `[Mod]` in its `mod.ini`. With [`HudFramework`](/keys/hudframework/) on, the file moves and removes interface elements, sets their default position, size and opacity, and sets the frame colours; a `hudlines.rcss`, `hud.rcss` or document of the same name in the mod folder replaces the game's. Without the file, nothing changes.
