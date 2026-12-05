---
title: Add Phobos passenger deletion
category: feature
release: 0.2.0
targets:
- type: system
  id: transports
  effect: changed
- type: key
  id: PassengerDeletion.Rate
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.Rate.SizeMultiply
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.UseCostAsRate
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.CostMultiplier
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.CostRateCap
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.AllowedHouses
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.DontScore
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.Soylent
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.SoylentMultiplier
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.SoylentAllowedHouses
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.DisplaySoylent
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.DisplaySoylentToHouses
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.ReportSound
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.Anim
  scope: aircrafttype
  effect: added
- type: key
  id: PassengerDeletion.UnderEMP
  scope: aircrafttype
  effect: added
credit: [MentalHomiega]
---

Transports now read the Phobos `PassengerDeletion` keys, which erase passengers one at a time, optionally paying the owner for them. A type without them keeps its passengers as before.
