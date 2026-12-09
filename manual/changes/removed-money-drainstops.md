---
title: Make Money.DrainAmount end the weapon when the house cannot pay
category: fix
release: 0.2.0
targets:
- type: key
  id: Money.DrainStops
  effect: removed
- type: key
  id: Money.DrainAmount
  effect: changed
credit:
- MentalHomiega
---

A charge-drain weapon with [`Money.DrainAmount`](/keys/money.drainamount/) now makes its first payment one `Money.DrainDelay` after it is switched on and pays every delay after that, as in Ares. Before, payments fell on the global frame count. A house that cannot afford a payment pays nothing, the weapon ends at once, and its charge starts again from empty. Before, the payment was skipped and the weapon stayed on. `Money.DrainStops` is removed; the ending is now the only behavior.
