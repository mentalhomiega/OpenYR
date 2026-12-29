---
title: Keep a shrinking list in the menus from reading rows past its end
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

When a list in the modern menus got shorter, such as the map list after a filter, the log could fill with "Data array index out of bounds". The rows that were about to go were still updated from the shorter list. The list now removes them first.
