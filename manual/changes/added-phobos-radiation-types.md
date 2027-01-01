---
title: Add the Phobos radiation types
category: feature
release: 0.2.0
targets:
- type: system
  id: radiation
  effect: changed
- type: key
  id: RadType
  effect: added
- type: key
  id: UseGlobalRadApplicationDelay
  effect: added
- type: key
  id: RadApplicationDelay.Building
  scope: global-rules
  effect: added
- type: key
  id: RadApplicationDelay.Building
  scope: radiationtype
  effect: added
- type: key
  id: RadBuildingDamageMaxCount
  scope: global-rules
  effect: added
- type: key
  id: RadBuildingDamageMaxCount
  scope: radiationtype
  effect: added
- type: key
  id: RadHasOwner
  scope: global-rules
  effect: added
- type: key
  id: RadHasOwner
  scope: radiationtype
  effect: added
- type: key
  id: RadHasInvoker
  scope: global-rules
  effect: added
- type: key
  id: RadHasInvoker
  scope: radiationtype
  effect: added
- type: key
  id: RadSiteWarhead.Detonate
  scope: global-rules
  effect: added
- type: key
  id: RadSiteWarhead.Detonate
  scope: radiationtype
  effect: added
- type: key
  id: RadSiteWarhead.Detonate.Full
  scope: global-rules
  effect: added
- type: key
  id: RadSiteWarhead.Detonate.Full
  scope: radiationtype
  effect: added
- type: key
  id: RadDurationMultiple
  scope: radiationtype
  effect: added
- type: key
  id: RadApplicationDelay
  scope: radiationtype
  effect: added
- type: key
  id: RadLevelMax
  scope: radiationtype
  effect: added
- type: key
  id: RadLevelDelay
  scope: radiationtype
  effect: added
- type: key
  id: RadLightDelay
  scope: radiationtype
  effect: added
- type: key
  id: RadLevelFactor
  scope: radiationtype
  effect: added
- type: key
  id: RadLightFactor
  scope: radiationtype
  effect: added
- type: key
  id: RadTintFactor
  scope: radiationtype
  effect: added
- type: key
  id: RadColor
  scope: radiationtype
  effect: added
- type: key
  id: RadSiteWarhead
  scope: radiationtype
  effect: added
credit: [MentalHomiega]
---

A weapon can name its kind of radiation with `RadType`, and each kind on the `[RadiationTypes]` list has its own strength, pace, color and warhead. Radiation can also hurt structures, count for the house that left it, and set off its warhead at each object. [Radiation](/systems/radiation/#radiation-types) describes it. Without these keys radiation works as before.
