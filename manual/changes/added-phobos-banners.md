---
title: Show the banners of Phobos
category: feature
release: 0.2.0
targets:
- type: key
  id: BannerTypes
  effect: added
- type: key
  id: PCX
  effect: added
- type: key
  id: SHP
  effect: added
- type: key
  id: SHP.Palette
  effect: added
- type: key
  id: SHP.RefreshAfterDelay
  effect: added
- type: key
  id: CSF
  effect: added
- type: key
  id: CSF.Color
  effect: added
- type: key
  id: CSF.Background
  effect: added
- type: key
  id: CSF.VariableFormat
  effect: added
- type: key
  id: Duration
  scope: bannertype
  effect: added
- type: key
  id: Delay
  scope: bannertype
  effect: added
- type: key
  id: ClampToScreen
  effect: added
- type: key
  id: Horizontal
  effect: added
- type: key
  id: Vertical
  effect: added
- type: system
  id: phobos-scripting
  effect: changed
credit: [MentalHomiega]
---

Trigger actions 800 and 801 show a banner over the map, which is a picture, a shape or a text with the value of a local or a global variable, and 802 takes it away. `[BannerTypes]` in the rules lists the kinds. The place is a percentage of the part of the map that the build panel leaves free, and saved games keep the banners.
