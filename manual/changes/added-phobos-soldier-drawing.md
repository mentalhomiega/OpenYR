---
title: Add the Phobos keys for how soldiers and disguises look
category: feature
release: 0.2.0
targets:
- type: system
  id: object-drawing
  effect: added
- type: key
  id: NotHuman.RandomDeathSequence
  scope: global-rules
  effect: added
- type: key
  id: NotHuman.RandomDeathSequence
  scope: technotype
  effect: added
- type: key
  id: OnlyUseLandSequences
  scope: global-rules
  effect: added
- type: key
  id: OnlyUseLandSequences
  scope: technotype
  effect: added
- type: key
  id: SecondaryFireSequenceLandOnly
  scope: global-rules
  effect: added
- type: key
  id: SecondaryFireSequenceLandOnly
  scope: technotype
  effect: added
- type: key
  id: DisguiseBlinkingVisibility
  effect: added
credit: [MentalHomiega]
---

`NotHuman.RandomDeathSequence`, `OnlyUseLandSequences` and `SecondaryFireSequenceLandOnly` choose the sequences of a soldier. `DisguiseBlinkingVisibility` names the houses that see a disguised object change between its disguise and itself. Without the key that is the owner, as in Yuri's Revenge; before, no soldier did.
