---
title: Keep a mod's armor types when a save is loaded
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A saved game loaded right after starting the program lost the armor types a mod declares in `[ArmorTypes]`, and with them every rule that applies only to Ares mods. An animation then dealt its damage with the fire warhead instead of its own, which killed Libra in the Mental Omega mission Hamartia.
