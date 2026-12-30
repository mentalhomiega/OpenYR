---
title: Ask the disk less often for optional files at the start
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The game looks for several hundred optional files when it starts, each in every search folder. It lists each folder once for that time instead of trying to open every name. The lists are dropped when the start is over, so a file added later through the Mods page or a download is found.
