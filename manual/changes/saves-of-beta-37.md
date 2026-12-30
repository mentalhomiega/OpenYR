---
title: Load the saves of Beta 36.3 to 37.3 again
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

Saves of Beta 36.3 to 37.3 load again. The members added for Phobos's triggers, scripts and drop crates were read from every save, so an older one was misread and the load failed after the running game had ended.
