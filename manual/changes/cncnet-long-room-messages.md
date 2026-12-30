---
title: Send long online room options in several lines
category: fix
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit:
- MentalHomiega
---

An online room now sends its options, its player list and its start message in several chat lines when one line cannot hold them. A room with about 14 computer players that each have a country, a color, a team and a start passed the limit of a line, and the host could not start the match.
