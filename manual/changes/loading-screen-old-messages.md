---
title: Clear the old messages from the loading screen
category: fix
release: 0.2.0
targets:
- type: key
  id: MessageSize
  scope: client-settings
  effect: changed
credit: [MentalHomiega]
---

The messages of the mission before no longer stand over the loading screen when a mission is restarted or another one follows. This happened when [`MessageSize`](/keys/messagesize/) was not 100, which `Auto` gives on larger screens.
