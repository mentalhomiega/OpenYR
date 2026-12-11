---
title: Mission browser names and groups epilogue maps
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

With a mod's mission list in use, a campaign the list does not name and whose map sets `EndOfGame=yes` appears in an Endings group after the list's groups. A campaign with no `Description=` is named by its map's `Name=` under `[Basic]` instead of its section name, so Mental Omega's epilogues read as Allied Epilogue, Soviet Epilogue, Epsilon Epilogue and Foehn Epilogue.
