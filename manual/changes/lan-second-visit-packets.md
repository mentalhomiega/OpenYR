---
title: Answer players who come back to the LAN lobby
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

Join and Accept work at once for a player who left the LAN lobby for the main menu and came back. A host could take the first packets of the second visit for repeats of the first and ignore them.
