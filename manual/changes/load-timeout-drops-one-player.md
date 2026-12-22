---
title: Drop only the player who failed to load
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

When one player of a network match crashed or lost the connection on the loading screen, every player listed after that one was dropped as well when the wait ran out, and the match broke apart. Only the player who did not finish loading is dropped now.
