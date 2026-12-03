---
title: Treat a band that holds no object as a click
category: fix
release: 0.2.0
targets:
- type: system
  id: band-selection
  effect: changed
credit: [MentalHomiega]
---

A selection box that holds no object when the button is released now acts as a click at the release point, as in Yuri's Revenge, unless left Shift is held. Before, it cleared the selection and gave no order, so a click made while the pointer was still moving was lost and the units were deselected. This dropped quick planning-mode clicks and quick move orders. A box that holds any object, of any owner, still selects as before.
