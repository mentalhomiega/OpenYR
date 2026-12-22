---
title: Select a control group as soon as its key is pressed
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

In the Modern control scheme a number key selects its group at once, and a second press still centres the view on it. Before, the selection waited 250 ms for a possible second press, so a click or a stop given straight after the key went to the units selected before.
