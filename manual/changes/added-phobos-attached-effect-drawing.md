---
title: Tint objects, step cumulative animations and move effects across type changes (Tint.Cumulative, CumulativeAnimations, AllowTransfer)
category: feature
release: 0.2.0
targets:
- type: key
  id: Tint.Cumulative
  effect: added
- type: key
  id: CumulativeAnimations
  effect: added
- type: key
  id: CumulativeAnimations.RestartOnChange
  effect: added
- type: key
  id: CumulativeAnimations.CountIncrement
  effect: added
- type: key
  id: Animation.HideIfAttachedWith
  effect: added
- type: key
  id: OpenTopped.UseTransportRangeModifiers
  effect: added
- type: key
  id: OpenTopped.CheckTransportDisableWeapons
  effect: added
credit:
- MentalHomiega
---

Attached effect types can tint and brighten their object, show one animation that follows the number of cumulative instances, hide their animation while another effect is present, and offset it on the screen. `AllowTransfer` and `AllowTransfer.Convert` decide which effects survive a deploy, an undeploy or a conversion, and an open-topped transport can pass its range modifiers and its `DisableWeapons` effect to the passengers that fire out of it.

The keys do nothing unless a mod sets them. Saves of the earlier revision are refused.
