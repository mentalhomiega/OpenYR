---
title: Count an Accept only for the options it was given for
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

In an online room, a guest's Accept now names the options it is for. An Accept that was on its way while the host changed the options no longer counts for the new ones; the guest presses the button again. Before, the host could start a match whose last change the guest had not accepted.
