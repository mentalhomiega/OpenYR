---
title: "Let aircraft cloak in Ares rules"
category: fix
release: 0.2.0
targets:
- type: system
  id: cloaking
  effect: changed
- type: key
  id: Cloakable
  scope: aircrafttype
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, an aircraft type with `Cloakable=yes` cloaks, and an object that can cloak by itself does so in the air as well, as in Ares. In Mental Omega the Black Widow, the Scout Raven, the Dybbuk transport and aircraft under Shadow Ring were always in plain view.
