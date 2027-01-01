---
title: Add the Phobos effects of warheads on their targets
category: feature
release: 0.2.0
targets:
- type: system
  id: warhead-effects
  effect: changed
- type: system
  id: critical-hits
  effect: changed
- type: key
  id: CreateGap
  effect: added
- type: key
  id: Reveal
  effect: added
- type: key
  id: ApplyPerTargetEffectsOnDetonate
  scope: global-rules
  effect: added
- type: key
  id: ApplyPerTargetEffectsOnDetonate
  scope: warheadtype
  effect: added
- type: key
  id: ChangeOwner
  effect: added
- type: key
  id: ChangeOwner.SetAsMindControl
  effect: added
- type: key
  id: ChangeOwner.MindControlAnim
  effect: added
- type: key
  id: BuildingSell
  effect: added
- type: key
  id: BuildingSell.IgnoreUnsellable
  effect: added
- type: key
  id: BuildingUndeploy
  effect: added
- type: key
  id: BuildingUndeploy.Leave
  effect: added
- type: key
  id: Ammo
  scope: warheadtype
  effect: added
- type: key
  id: ReverseEngineer
  effect: added
- type: key
  id: ReturnWarhead
  effect: added
- type: key
  id: ReturnWarhead.Damage
  effect: added
- type: key
  id: ReturnWarhead.Chance
  effect: added
- type: key
  id: ReturnWarhead.ApplyChancePerTarget
  scope: global-rules
  effect: added
- type: key
  id: ReturnWarhead.ApplyChancePerTarget
  scope: warheadtype
  effect: added
- type: key
  id: ReturnWarhead.FullDetonation
  effect: added
- type: key
  id: ReturnWarhead.AffectsTarget
  effect: added
- type: key
  id: ReturnWarhead.AffectsHouse
  effect: added
- type: key
  id: PenetratesTransport.Level
  scope: global-rules
  effect: added
- type: key
  id: PenetratesTransport.Level
  scope: warheadtype
  effect: added
- type: key
  id: PenetratesTransport.Level
  scope: technotype
  effect: added
- type: key
  id: PenetratesTransport.PassThrough
  effect: added
- type: key
  id: PenetratesTransport.FatalRate
  effect: added
- type: key
  id: PenetratesTransport.DamageMultiplier
  scope: warheadtype
  effect: added
- type: key
  id: PenetratesTransport.DamageMultiplier
  scope: technotype
  effect: added
- type: key
  id: PenetratesTransport.DamageAll
  effect: added
- type: key
  id: PenetratesTransport.CleanSound
  effect: added
- type: key
  id: Taunt
  effect: added
- type: key
  id: IvanBomb.Detonate
  effect: added
- type: key
  id: IvanBomb.Detonate.SameInvokerOnly
  effect: added
- type: key
  id: IvanBomb.Detonate.PenetratesTransport
  effect: added
- type: key
  id: IvanBomb.Detonate.PenetratesGarrison
  effect: added
- type: key
  id: IvanBomb.Detonate.AffectsParasite
  effect: added
- type: key
  id: IvanBomb.Detonate.AffectTypes
  effect: added
- type: key
  id: PenetratesTransport.PassThroughMultiplier
  effect: added
- type: key
  id: PenetratesTransport.FatalRateMultiplier
  effect: added
credit: [MentalHomiega]
---

A warhead can change the owner, the type or the ammunition of its targets, sell or undeploy structures, answer with a second warhead, reach the passengers of transports, set off Ivan bombs, make targets attack the firer and learn their technology. Where it bursts it can leave crates, reveal the map or cover it with a gap. [Warhead conditions and effects](/systems/warhead-effects/#what-else-a-warhead-does) describes the keys.
