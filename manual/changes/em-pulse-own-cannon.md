---
title: Fire each EM pulse superweapon from the structure that grants it
category: fix
release: 0.2.0
targets:
- type: system
  id: emp-pulse
  effect: changed
credit: [MentalHomiega]
---

An EM pulse superweapon without `EMPulse.Cannons=` is now fired by the cannons that grant it. Before, the cannon nearest the target fired, so Mental Omega's Mercury Strike could go off as a Backwarp and a Backwarp as a Mercury Strike. Each cannon now keeps its own target, and `EMPulse.PulseBall=` and `EMPulse.PulseDelay=` take effect.
