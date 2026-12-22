---
title: Run the Windows game on Linux through Proton or Wine
category: feature
release: 0.2.0
targets: []
credit:
- MentalHomiega
---

An experimental Linux package holds the Windows programs and a script, `openyr.sh`, that finds Yuri's Revenge and starts the game with Proton, `umu-run` or Wine. On Wine and Proton the game starts Direct3D 12 or Vulkan only when the player chose it, and tries OpenGL when Direct3D 11 does not start. The debug log, crash reports and out-of-sync reports name the Wine version there.

Installing a mod from a folder, and making a CnCNet client copy, no longer end the game on Wine 9.0.
