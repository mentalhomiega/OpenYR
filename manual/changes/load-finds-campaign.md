---
title: Find a saved game's campaign by name
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A saved mission recorded its campaign by its place in the list. After another mission pack was turned on or off, the loaded mission took its files from the wrong pack, its win was recorded for the wrong one, and winning the last mission could crash the game. The save now records the campaign's name. A mission whose pack is turned off can still be played, without a campaign.
