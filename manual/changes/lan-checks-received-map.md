---
title: Check the map a LAN host sends before it is stored
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A LAN guest stored and played whatever file the host sent as the map of the room. The guest now compares its name, length and `[Digest]` with what the room says. When one differs, nothing is stored, a message says so and the guest leaves the match. A map without a digest, and the random map, are compared by name and length. A host could also replace a guest's own saved random map with another; a random map sent by the host now replaces only the game's own working copy.
