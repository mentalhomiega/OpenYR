---
title: Let warheads strip disguises and end mind control (RemoveDisguise, RemoveMindControl)
category: feature
release: 0.2.0
targets:
- type: key
  id: RemoveDisguise
  effect: added
- type: key
  id: RemoveMindControl
  effect: added
- type: key
  id: RemoveMindControl.Silent
  effect: added
- type: key
  id: MindControl.Permanent.ReplaceSilent
  effect: added
credit: [MentalHomiega]
---

Warheads can now strip disguises with `RemoveDisguise` and free objects from mind control with `RemoveMindControl`, as in Phobos. `RemoveMindControl.Silent` and `MindControl.Permanent.ReplaceSilent` mute the release sound. Warheads without the keys work as before.
