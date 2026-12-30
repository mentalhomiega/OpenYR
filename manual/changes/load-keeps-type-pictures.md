---
title: Find the same art after a load as in a new game
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

An animation or overlay that has only a generic file, with `G` as the second letter of its name, was invisible after a load. The working parts of the Grinder are such an animation. A unit whose icon file is missing lost the blank icon that stands in for it. A load now looks for the same files as a new game.
