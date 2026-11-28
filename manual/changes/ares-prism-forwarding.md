---
title: Add Ares prism forwarding networks
category: feature
release: 0.2.0
targets:
- type: key
  id: PrismForwarding
  effect: added
- type: key
  id: PrismForwarding.Targets
  effect: added
- type: key
  id: PrismForwarding.MaxFeeds
  effect: added
- type: key
  id: PrismForwarding.MaxChainLength
  effect: added
- type: key
  id: PrismForwarding.MaxNetworkSize
  effect: added
- type: key
  id: PrismForwarding.SupportModifier
  effect: added
- type: key
  id: PrismForwarding.DamageAdd
  effect: added
- type: key
  id: PrismForwarding.ToAllies
  effect: added
- type: key
  id: PrismForwarding.BreakSupport
  effect: added
- type: key
  id: PrismForwarding.ChargeDelay
  effect: added
- type: key
  id: PrismForwarding.SupportWeapon
  effect: added
- type: key
  id: PrismForwarding.EliteSupportWeapon
  effect: added
- type: key
  id: PrismForwarding.Intensity
  effect: added
credit: [MentalHomiega]
---

Under Ares rules, prism towers gather their supporters with the `PrismForwarding.*` keys: any structure type can take part with its own role, towers can feed each other in chains limited per tower and per network, supporters can be allied, and each supporter adds its own damage and multiplier to the shot. A support weapon sets the support range, rest time, sound and beam, drawn from `AlternateFLH0` or `AlternateFLH1`, and `PrismForwarding.Intensity` thickens the beams of long chains. An overpowered firing tower fires its `Secondary`. Rules without `[ArmorTypes]` keep the stock prism support.
