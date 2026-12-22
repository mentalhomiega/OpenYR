---
title: Accept packets of a tunnelled match from the tunnel only
category: fix
release: 0.2.0
targets:
- type: system
  id: network-packet-validation
  effect: changed
credit:
- MentalHomiega
---

In a match through a tunnel server, the game now ignores packets that come from any other address.
