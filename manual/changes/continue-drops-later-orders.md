---
title: Drop the last orders of a player left behind by Continue
category: fix
release: 0.2.0
targets:
- type: system
  id: out-of-sync-recovery
  effect: changed
credit:
- MentalHomiega
---

When the players of a network match continue without one who went out of sync, no machine runs the orders that player had given for later frames. Machines that had received different ones could go out of sync with each other.
