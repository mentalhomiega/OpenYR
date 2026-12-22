---
title: Compare the games of all sixteen players before a match
category: fix
release: 0.2.0
targets:
- type: system
  id: network-packet-validation
  effect: changed
credit:
- MentalHomiega
---

The check that every player runs the same game now covers the ninth player and later ones. Their reports were ignored, and each match with more than eight people waited two seconds for them.
