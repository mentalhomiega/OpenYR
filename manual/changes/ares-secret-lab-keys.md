---
title: Draw tech secret lab items as Ares does
category: feature
release: 0.2.0
targets:
- type: key
  id: SecretLab.PossibleBoons
  effect: added
- type: key
  id: SecretLab.GenerateOnCapture
  effect: added
- type: key
  id: SecretLab.RequiredHouses
  effect: added
- type: key
  id: SecretLab.ForbiddenHouses
  effect: added
credit: [MentalHomiega]
---

In Ares rules, a tech secret lab draws its item when a playing country first gets it, uniformly from the items that country cannot build yet: from the lab's `SecretLab.PossibleBoons`, or from the `[General]` secret lists. `SecretLab.GenerateOnCapture=yes` draws again on every capture, and an item's `SecretLab.RequiredHouses` and `SecretLab.ForbiddenHouses` limit which countries can draw it. Rules without `[ArmorTypes]` draw as before.
