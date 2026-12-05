---
title: List a mod's loose map whose Basic section is far into the file
category: fix
release: 0.2.0
targets:
- type: key
  id: MultiplayerOnly
  effect: changed
credit:
- MentalHomiega
---

A loose `.MAP` file with [`MultiplayerOnly=yes`](/keys/multiplayeronly/) is now listed in the skirmish and network map lists wherever its `[Basic]` section stands in the file. Before, only the first 256 KB were searched, so a map whose `[Basic]` section came later, such as most Mental Omega co-op missions, was left out of the lists.
