---
title: Drop a LAN player whose game is gone
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A player whose game crashed or lost the network stayed in the LAN room for good, Kick Player did nothing about them, and a guest whose host was gone sat in a dead room. After 20 seconds without a word the host now drops such a player and says so in the chat, and a guest leaves with a message. Kick Player takes the player out at once.
