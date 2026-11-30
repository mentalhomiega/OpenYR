---
title: Raise combat alerts when units are hit (CombatAlert)
category: feature
release: 0.2.0
targets:
- type: key
  id: CombatAlert
  effect: added
- type: key
  id: CombatAlert.Default
  effect: added
- type: key
  id: CombatAlert.IgnoreBuilding
  effect: added
- type: key
  id: CombatAlert.SuppressIfInScreen
  effect: added
- type: key
  id: CombatAlert.Interval
  effect: added
- type: key
  id: CombatAlert.SuppressIfAllyDamage
  effect: added
- type: key
  id: CombatAlert.MakeAVoice
  effect: added
- type: key
  id: CombatAlert.UseFeedbackVoice
  effect: added
- type: key
  id: CombatAlert.UseAttackVoice
  effect: added
- type: key
  id: CombatAlert.UseEVA
  effect: added
- type: key
  id: CombatAlert.NotBuilding
  effect: added
- type: key
  id: CombatAlert.EVA
  effect: added
- type: key
  id: CombatAlert.Suppress
  effect: added
credit: [MentalHomiega]
---

With `CombatAlert=yes` in `[AudioVisual]` of `rulesmd.ini`, a hit on one of the player's units raises a radar event and can play the unit's feedback or attack voice or an EVA line, at most once per `CombatAlert.Interval` frames. The other `CombatAlert.*` keys choose which objects, hits and sounds count.
