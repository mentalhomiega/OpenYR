---
title: Keep a mission's own armor types when a save is loaded
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A saved game of a mission that declares armor types in its own `[ArmorTypes]` lost them when it was loaded after a restart of the game or after another mission. Every warhead then did full damage to objects with such an armor, as in 31 missions of Mental Omega. Saves made with Beta 36.3 to 37 get the armor types back too.
