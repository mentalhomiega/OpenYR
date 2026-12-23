---
title: HDR output after the graphics card restarts
category: fix
release: 0.2.0
targets:
- type: key
  id: HDROutput
  effect: changed
credit: [MentalHomiega]
---

HDR output comes back when the graphics card restarted while no HDR display was on, for example with the display switched off. The game stayed in SDR until it was started again. It now turns HDR on again when the window gets the focus or changes display.
