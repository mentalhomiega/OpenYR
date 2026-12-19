---
title: Sort mods on the Mods screen into total conversions, submods and mission packs
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

The Mods screen is now a tree. A mod's [`mod.ini`](/formats/mod-ini/) can say `Type=total`, `Type=submod` or `Type=missions`, and a submod or mission pack names the mod it goes on with `For=`. One total conversion, or Yuri's Revenge, is chosen at a time; a submod or mission pack turns on its game with it, and mission packs and submods of one game can be on together. `Mods=` keeps its plain comma list, written in the order total conversion, mission packs, submods, ordinary mods. A mod without a `Type` takes its kind from the mod list the game ships.
