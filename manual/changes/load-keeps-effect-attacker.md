---
title: Keep the attacker of an attached effect across a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

An attached effect whose animation is hidden for a while, such as under a cloak, gave the animation back to the wrong house after a load. The attacker is now in the save.
