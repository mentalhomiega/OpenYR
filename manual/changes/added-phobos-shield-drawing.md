---
title: Draw Phobos shields as strength bars, tints and idle animations, and change them with warheads (Pips, Tint, Shield.Respawn, Shield.AttachTypes)
category: feature
release: 0.2.0
targets:
- type: key
  id: Pips
  effect: added
- type: key
  id: Pips.Building
  effect: added
- type: key
  id: Pips.Shield
  effect: added
- type: key
  id: Pips.Shield.Background
  effect: added
- type: key
  id: Pips.Shield.Building
  effect: added
- type: key
  id: Pips.Shield.Building.Empty
  effect: added
- type: key
  id: Shield.ConditionRed
  effect: added
- type: key
  id: Shield.ConditionYellow
  effect: added
- type: key
  id: Shield.AttachTypes
  effect: added
- type: key
  id: Shield.RemoveTypes
  effect: added
- type: key
  id: Shield.RemoveAll
  effect: added
- type: key
  id: Shield.ReplaceOnly
  effect: added
- type: key
  id: Shield.ReplaceNonRespawning
  effect: added
- type: key
  id: Shield.MinimumReplaceDelay
  effect: added
- type: key
  id: Shield.InheritStateOnReplace
  effect: added
- type: key
  id: Shield.Respawn.Duration
  effect: added
- type: key
  id: Shield.Respawn.Amount
  effect: added
- type: key
  id: Shield.Respawn.Rate
  effect: added
- type: key
  id: Shield.Respawn.RestartInCombat
  effect: added
- type: key
  id: Shield.Respawn.RestartInCombatDelay
  effect: added
- type: key
  id: Shield.Respawn.RestartTimer
  effect: added
- type: key
  id: Shield.Respawn.Anim
  effect: added
- type: key
  id: Shield.Respawn.Weapon
  effect: added
- type: key
  id: Shield.Respawn.Types
  effect: added
- type: key
  id: Shield.SelfHealing.Duration
  effect: added
- type: key
  id: Shield.SelfHealing.Amount
  effect: added
- type: key
  id: Shield.SelfHealing.Rate
  effect: added
- type: key
  id: Shield.SelfHealing.RestartInCombat
  effect: added
- type: key
  id: Shield.SelfHealing.RestartInCombatDelay
  effect: added
- type: key
  id: Shield.SelfHealing.RestartTimer
  effect: added
- type: key
  id: Shield.SelfHealing.Types
  effect: added
- type: key
  id: Tint.Color
  effect: added
- type: key
  id: Tint.Intensity
  effect: added
- type: key
  id: Tint.VisibleToHouses
  effect: added
credit:
- MentalHomiega
---

A shield draws a strength bar beside the object's health bar, with the pip frames, frame sheet and height that its shield type and the `[AudioVisual]` defaults set, and can tint the object and run an idle animation. Warheads can attach, remove, respawn and heal shields with the `Shield.*` keys, and a shield moves with its object when it deploys, undeploys or changes type.

Nothing changes for an object without a `ShieldType`, and a mod that does not set the keys draws what it drew before. Saves of the earlier revision are refused.
