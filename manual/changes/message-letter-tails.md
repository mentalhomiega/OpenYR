---
title: Show the tails of letters in a message above another one
category: fix
release: 0.2.0
targets:
- type: key
  id: MessageSize
  scope: client-settings
  effect: changed
credit: [MentalHomiega]
---

At 3840x2160, and at any size with `MessageSize=100`, the background of each message covered the lowest rows of the line above it, so the letters g, p, q and y lost their tails in every line but the last. The letters are whole now.
