---
title: Let garrisoned soldiers out when their house is sent to hunt
category: fix
release: 0.2.0
targets:
- type: system
  id: garrisons
  effect: changed
credit: [MentalHomiega]
---

The All to Hunt trigger action now empties the garrisoned structures of the house it names, as gamemd's all to hunt order does. The soldiers come out, leave their team and hunt with the rest of the house. The order also now walks the house's objects from the last to the first, and a computer house's Insignificant object that a unit has mind controlled is destroyed by it.
