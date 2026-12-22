---
title: Let the sound keys of a super weapon replace its stock sound
category: fix
release: 0.2.0
targets:
- type: key
  id: SW.ActivationSound
  scope: superweapontype
  effect: changed
- type: key
  id: SW.Sound
  scope: superweapontype
  effect: changed
credit:
- MentalHomiega
---

[`SW.ActivationSound`](/keys/sw.activationsound/) takes the place of the stock sound of a psychic dominator, a nuclear missile and a lightning storm, and plays when the storm breaks. [`SW.Sound`](/keys/sw.sound/) takes the place of the stock sound of a psychic reveal. Both sounds used to play.
