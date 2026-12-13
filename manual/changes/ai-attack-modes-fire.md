---
title: Computer houses no longer fire Attack-mode super weapons
category: fix
release: 0.2.0
targets:
- type: key
  id: AIAttackModesFire
  effect: added
credit: [MentalHomiega]
---

A computer house no longer fires a super weapon whose `SW.AITargeting` is `Attack`, `LowPower` or `LowPowerAttack`. In the real Mental Omega the Psychic Flash, which uses `Attack`, never activated in four long skirmish runs although the house was attacked, and we fired it every time. `AIAttackModesFire=yes` in `[General]` brings back the old rule: `Attack` fires once a structure of the house was hit in the last minute, `LowPower` while the house is short of power. A player's `SW.AutoFire` weapon is not changed.
