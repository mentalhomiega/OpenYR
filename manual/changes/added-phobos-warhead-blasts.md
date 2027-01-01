---
title: Add the Phobos keys for blast animations, light and debris
category: feature
release: 0.2.0
targets:
- type: system
  id: warhead-effects
  effect: changed
- type: key
  id: AnimList.PickRandom
  effect: added
- type: key
  id: AnimList.CreateAll
  effect: added
- type: key
  id: AnimList.CreationInterval
  effect: added
- type: key
  id: AnimList.ScatterMin
  effect: added
- type: key
  id: AnimList.ScatterMax
  effect: added
- type: key
  id: SplashList
  scope: warheadtype
  effect: added
- type: key
  id: SplashList.PickRandom
  effect: added
- type: key
  id: SplashList.CreateAll
  effect: added
- type: key
  id: SplashList.CreationInterval
  effect: added
- type: key
  id: SplashList.ScatterMin
  effect: added
- type: key
  id: SplashList.ScatterMax
  effect: added
- type: key
  id: CreateAnimsOnZeroDamage
  scope: global-rules
  effect: added
- type: key
  id: CreateAnimsOnZeroDamage
  scope: warheadtype
  effect: added
- type: key
  id: Conventional.IgnoreUnits
  scope: global-rules
  effect: added
- type: key
  id: Conventional.IgnoreUnits
  scope: warheadtype
  effect: added
- type: key
  id: PlayAnimUnderground
  effect: added
- type: key
  id: PlayAnimAboveSurface
  effect: added
- type: key
  id: AnimZAdjust
  effect: added
- type: key
  id: WarheadAnimZAdjust
  effect: added
- type: key
  id: ShakeIsLocal
  scope: global-rules
  effect: added
- type: key
  id: ShakeIsLocal
  scope: warheadtype
  effect: added
- type: key
  id: CombatLightDetailLevel
  scope: global-rules
  effect: added
- type: key
  id: CombatLightDetailLevel
  scope: warheadtype
  effect: added
- type: key
  id: CombatLightDetailLevel.CheckColored
  scope: global-rules
  effect: added
- type: key
  id: CombatLightDetailLevel.CheckColored
  scope: warheadtype
  effect: added
- type: key
  id: CombatLightChance
  effect: added
- type: key
  id: CLIsBlack
  effect: added
- type: key
  id: Debris.Conventional
  scope: global-rules
  effect: added
- type: key
  id: Debris.Conventional
  scope: warheadtype
  effect: added
- type: key
  id: DebrisAnims
  scope: warheadtype
  effect: added
- type: key
  id: DebrisTypes.Limit
  effect: added
- type: key
  id: DebrisMinimums
  effect: added
credit: [MentalHomiega]
---

A warhead can pick, scatter and space out its animations, have its own splashes over water, limit its flash and its screen shake, and share its debris out over its types. [Warhead conditions and effects](/systems/warhead-effects/#what-a-blast-looks-like) describes the keys.
