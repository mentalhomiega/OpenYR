---
title: Set up teams of the computer player as Phobos does
category: feature
release: 0.2.0
targets:
- type: key
  id: TeamDelays.DynamicType
  effect: added
- type: key
  id: TeamDelays.Count1
  effect: added
- type: key
  id: SetRecruitableOnLiberate
  scope: global-rules
  effect: added
- type: key
  id: SetRecruitableOnLiberate
  scope: teamtype
  effect: added
- type: key
  id: AIChronoSphereSW
  effect: added
- type: key
  id: AIChronoWarpSW
  effect: added
- type: key
  id: ParaDropAircraft
  effect: added
- type: key
  id: AllowDeployControlledMCV
  effect: added
- type: system
  id: phobos-scripting
  effect: changed
credit: [MentalHomiega]
---

`TeamDelays.Count1` to `TeamDelays.Count8` give the time between two teams by the number of players, which `TeamDelays.DynamicType` counts. `SetRecruitableOnLiberate` says whether another team may take a unit that its team lets go, `AIChronoSphereSW` and `AIChronoWarpSW` name the super weapons with which a team chronoshifts, and `ParaDropAircraft` names the plane that drops a team. `AllowDeployControlledMCV=yes` lets a construction vehicle under mind control deploy, and the construction yard stays under that control.

With rules made for Ares, whose maps Phobos shares, the script line Deploy drives a vehicle without room to a place where its structure fits, a building that a trigger creates builds up, and mind control passes to what a vehicle deploys into. Play Animation takes a third field that makes the animation do its damage, and Save Game puts the text it names into the save's description.
