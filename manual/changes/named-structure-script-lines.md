---
title: Let team script lines name the structure they mean
category: feature
release: 0.2.0
targets:
- type: system
  id: phobos-scripting
  effect: changed
credit: [MentalHomiega]
---

The script lines `46`, `47`, `56` and `58` take the name of a structure type in place of a number, and after it `low`, `high`, `near` or `far`, as in `0=47,NAPOWR,far`. Without that word the nearest structure is meant.
