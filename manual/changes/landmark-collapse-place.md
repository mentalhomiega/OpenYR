---
title: Play the collapse of a landmark where it stood
category: fix
release: 0.2.0
targets:
- type: key
  id: DestroyAnim
  effect: changed
credit:
- MentalHomiega
---

The collapse animation of a landmark (`DestroyAnim=`) now starts at the corner its picture is drawn from, as in Yuri's Revenge. Before, it started at the middle of the footprint and played half the landmark's size too low on the screen.
