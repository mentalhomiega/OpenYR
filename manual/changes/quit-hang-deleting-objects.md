---
title: Quit without restoring missions while every object is deleted
category: fix
release: 0.2.0
targets:
- type: system
  id: leaving-a-match
  effect: changed
credit:
- MentalHomiega
---

Quitting or leaving a match no longer restores the suspended mission of an object whose target is being deleted with the rest of the map. Before, a large Mental Omega Gedo Edition co-op mission could stop responding at quit while a soldier looked for a place to stand among objects that were already deleted.
