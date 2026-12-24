---
title: A busy frame after quiet ones keeps all of its draws
category: fix
release: 0.2.0
targets:
- type: system
  id: high-frame-rate-drawing
  effect: changed
credit:
- MentalHomiega
---

With GPU drawing, a frame that needed many more draw calls than the frames before it no longer loses its last ones. The graphics library sized its draw lists by the frames before and dropped what did not fit, so the first busy frame after a quiet stretch could miss what it drew last for that one frame.
