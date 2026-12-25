---
title: Fix a crash when towers with searchlights change owner
category: fix
release: 0.2.0
targets:
- type: system
  id: trigger-springing
  effect: changed
credit: [MentalHomiega]
---

When a trigger handed over several towers whose searchlights share one alarm trigger, the alarm could spring for a tower whose searchlight no longer belonged to a building, and the game crashed. Such a searchlight now takes no new target; it is removed a moment later, as before. The original game has the same flaw. In Mental Omega's Warranty Void, the crash came when the engineer captured the Psychic Beacon.
