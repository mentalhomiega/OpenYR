---
title: Keep repeated path search failures from filling the debug log
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

Soldiers that a team sends to garrison a structure they cannot reach search for a path again on every frame, as in the original game, and each search wrote a line to the debug log. In a long mission these lines filled its 64 MB and the rest of the game went unrecorded. The log now gets the first line for a pair of cells and then one in every thousand.
