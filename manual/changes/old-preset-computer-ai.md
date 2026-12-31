---
title: Load old presets with the default AI
category: fix
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

A skirmish preset from a version without a choice of AI took the AI the lobby had at that moment. It now takes the AI that `MPComputerAI` names, which is Classic by default.
