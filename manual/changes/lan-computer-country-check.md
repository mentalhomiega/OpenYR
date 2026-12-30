---
title: Refuse a computer player's country that the game does not have
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

A LAN guest now drops the host's list of computer players when it names a country the guest's game does not have, as it already did for the list of people. Before, such a country was read past the end of the country list when the match started.
