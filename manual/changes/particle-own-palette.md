---
title: Draw particles in the animation palette unless they set Palette
category: fix
release: 0.2.0
targets:
- type: key
  id: Palette
  scope: particletype
  effect: changed
- type: key
  id: CustomPalette
  scope: particletype
  effect: removed
credit:
- MentalHomiega
---

A particle draws through the shared animation palette unless its own section sets [`Palette=`](/keys/palette/#scope-particletype), as in Yuri's Revenge and Ares. It no longer takes the [`CustomPalette=`](/keys/custompalette/) of its picture's art section, which is for animations and projectiles. The beam of Mental Omega's Rahn drew as dark specks on the ground and is light blue again. The beam of Alize had the same fault.
