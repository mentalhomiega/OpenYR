---
title: Limit a sonar pulse to water
category: fix
release: 0.2.0
targets:
- type: key
  id: SW.AffectsTarget
  scope: superweapontype
  effect: changed
credit:
- MentalHomiega
---

A `Type=SonarPulse` weapon reads [`SW.AffectsTarget`](/keys/sw.affectstarget/) and, without the key, decloaks only what is on water, as in Ares.
