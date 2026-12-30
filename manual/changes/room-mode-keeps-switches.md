---
title: Keep the host's Bases and Allies Allowed when a mode sets them
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

A game mode that sets Bases or Allies Allowed, such as Free For All or Unholy Alliance, no longer replaces the host's own choice in a LAN or online room. The switch shows what the mode plays, and the host's choice is back in the next mode. Before, changing any other option in such a mode kept the mode's setting for every later match.
