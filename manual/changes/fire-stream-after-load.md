---
title: Keep fire streams swinging after a load in a newly started game
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The particles of a system with `BehavesLike=Fire` fly to the same places after a saved game is loaded in a newly started game as before the save. Before, the stream no longer swung from side to side and flew straight at its target, so its particles hit other places than in the saved game.
