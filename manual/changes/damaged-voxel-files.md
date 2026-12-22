---
title: Load a mod with damaged voxel files
category: fix
release: 0.2.0
targets:
- type: format
  id: vxl-hva
  effect: changed
credit: [MentalHomiega]
---

A cut-off or damaged `.VXL` beside a good `.HVA` crashed the game while the rules loaded, or the first time the unit was drawn. A model that cannot be read is now left out, damaged columns of voxels are not drawn, and sections the `.HVA` does not move stay in place, where they jumped about before. The debug log names the file.
