---
title: Add the Phobos keys for where and how an animation is drawn
category: feature
release: 0.2.0
targets:
- type: system
  id: animation-settings
  effect: changed
- type: key
  id: XDrawOffset
  effect: added
- type: key
  id: XDrawOffset.ApplyBracketWidth
  effect: added
- type: key
  id: XDrawOffset.InvertBracketShift
  effect: added
- type: key
  id: XDrawOffset.BracketAdjust
  effect: added
- type: key
  id: XDrawOffset.BracketAdjust.Buildings
  effect: added
- type: key
  id: YDrawOffset.ApplyBracketHeight
  effect: added
- type: key
  id: YDrawOffset.InvertBracketShift
  effect: added
- type: key
  id: YDrawOffset.BracketAdjust
  effect: added
- type: key
  id: YDrawOffset.BracketAdjust.Buildings
  effect: added
- type: key
  id: XDrawOffset.ApplyBracketHeight
  effect: added
- type: key
  id: AttachedAnimPosition
  effect: added
- type: key
  id: Layer.UseObjectLayer
  effect: added
- type: key
  id: Tiled.Interval
  effect: added
- type: key
  id: Tiled.AlignToCenter
  effect: added
- type: key
  id: TheaterPalette
  effect: added
- type: key
  id: AltPalette.ApplyLighting
  effect: added
- type: key
  id: HideIfNoOre.Threshold
  effect: added
credit: [MentalHomiega]
---

An animation can be moved sideways or to the selection bracket of its object, sit in the middle of its object or on the ground under it, and share its layer. Tiled animations can set their spacing. [Animations of Phobos mods](/systems/animation-settings/#place) describes the keys.
