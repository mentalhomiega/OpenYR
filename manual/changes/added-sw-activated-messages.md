---
title: Give each side its own superweapon messages
category: feature
release: 0.2.0
targets:
- type: key
  id: Message.Activated.Owner
  effect: added
- type: key
  id: Message.Activated.Allies
  effect: added
- type: key
  id: Message.Activated.Enemies
  effect: added
- type: key
  id: EVA.Activated.Owner
  effect: added
- type: key
  id: EVA.Activated.Allies
  effect: added
- type: key
  id: EVA.Activated.Enemies
  effect: added
credit: [MentalHomiega]
---

A superweapon in `rulesmd.ini` can show one message and play one EVA line for the player who fires it, another for allies and another for everyone else.
