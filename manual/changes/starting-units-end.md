---
title: Finish loading when the starting units do not fit
category: fix
release: 0.2.0
targets:
- type: system
  id: starting-forces
  effect: changed
credit: [MentalHomiega]
---

A match with starting units stayed on the loading screen when the ground around a start could not hold them all, or when a map or mod made every infantry type free. A house now stops after a hundred units in a row found no place, and a free unit counts as one of average price.
