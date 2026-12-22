---
title: Let units look into a gap generator's shroud
category: fix
release: 0.2.0
targets:
- type: key
  id: GapGenerator
  effect: changed
- type: key
  id: GapRadiusInCells
  effect: changed
credit: [MentalHomiega]
---

Units now uncover the ground they see inside an enemy [gap generator's](/systems/map-visibility/#gap-generators) shroud, as in Yuri's Revenge. The ground closes again within 120 frames after they leave. Before, the shroud stayed black even around units standing in it. The radar of the generator's owner and allies also shows the covered ground at half brightness.
