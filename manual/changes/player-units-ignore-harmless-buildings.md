---
title: Keep a player's idle units off armed buildings that pose no threat
category: fix
release: 0.2.0
targets:
- type: key
  id: ThreatPosed
  effect: changed
- type: system
  id: target-selection
  effect: changed
credit:
- MentalHomiega
---

A player's units no longer attack an enemy building by themselves when its `ThreatPosed` is `0`, even when the building is armed, as in Yuri's Revenge. The game tested the range of the building's weapon instead. In the stock rules this concerns anti-air defenses and structures that leave the key out, such as the Grand Cannon. Mods give many production and support buildings a hidden weapon, and a player's units attacked those on sight.
