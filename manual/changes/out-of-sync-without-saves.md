---
title: Leave Load Game out of the out-of-sync dialog when there is nothing to load
category: fix
release: 0.2.0
targets:
- type: system
  id: out-of-sync-recovery
  effect: changed
credit:
- MentalHomiega
---

When a network match goes out of sync and has no saved game, the dialog says so and shows Continue and Quit. Before, its text told the host to press Load Game while the button was gray.
