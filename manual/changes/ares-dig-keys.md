---
title: Read the Ares dig animation and sound keys
category: feature
release: 0.2.0
targets:
- type: key
  id: DigIn
  effect: added
- type: key
  id: DigOut
  effect: added
- type: key
  id: DigInSound
  effect: added
- type: key
  id: DigOutSound
  effect: added
credit: [MentalHomiega]
---

A vehicle type with the tunnel locomotor can set its own dig-in and dig-out animations with `DigIn` and `DigOut`, and its own sounds with `DigInSound` and `DigOutSound`, in place of `[AudioVisual] Dig` and `DigSound`. Types without the keys dig as before.
