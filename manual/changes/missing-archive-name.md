---
title: Name the absent archive when the game cannot start
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A start without `ra2md.mix` said that `CACHEMD.MIX` was missing, a file inside that archive, and a start without `language.mix` named no file. The message names whichever of `ra2md.mix`, `ra2.mix`, `langmd.mix` and `language.mix` is absent.
