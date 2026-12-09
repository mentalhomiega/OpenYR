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

A charge-drain weapon with [`Money.DrainAmount`](/keys/money.drainamount/) now pays whenever `Money.DrainDelay` divides the weapon's remaining active time, so the payments are counted back from the end of the active period, as in real Mental Omega runs. Before, payments fell on the global frame count. A house that cannot afford a payment pays nothing, the weapon ends at once, and its charge starts again from empty. Before, the payment was skipped and the weapon stayed on. `Money.DrainStops` is removed; the ending is now the only behavior.
