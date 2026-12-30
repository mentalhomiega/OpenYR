---
title: End the glow over a building moved by Chronolift
category: fix
release: 0.2.0
targets:
- type: key
  id: SW.Animation
  scope: superweapontype
  effect: changed
- type: system
  id: superweapons
  effect: changed
credit:
- MentalHomiega
---

A `Type=ChronoWarp` weapon no longer plays its own [`SW.Animation`](/keys/sw.animation/), [`SW.Sound`](/keys/sw.sound/) or radar event at the target, as in Ares, which reads only its targeting and cursor keys. Mental Omega's Chronolift names an endless animation there, so the portal stayed over the moved building for the rest of the match.
