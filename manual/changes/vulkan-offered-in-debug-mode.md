---
title: Offer Vulkan in the Graphics API list only in Debug mode
category: fix
release: 0.2.0
targets:
- type: key
  id: Renderer
  scope: client-settings
  effect: changed
credit: [MentalHomiega]
---

The Graphics API list on the Display settings leaves out Vulkan unless Debug mode is on or Vulkan is already the saved value. Vulkan froze a whole PC in testing. `Renderer=3` still selects it.
