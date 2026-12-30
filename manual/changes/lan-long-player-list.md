---
title: List every player of a LAN room with long names
category: fix
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit:
- MentalHomiega
---

A LAN host now sends the players that do not fit in its options message in a second one. The message holds 900 bytes, and sixteen players with long names in Chinese, Japanese or Korean letters need more. Before, the players at the end of the list were missing, and the guests took them out of the room.
