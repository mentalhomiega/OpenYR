---
title: Check a remembered failed path search in cell order
category: performance
release: 0.2.0
targets:
- type: system
  id: route-search
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A remembered failed path search is skipped only after every step it was refused has been asked again. The refused steps are now kept in cell order and the cells of the steps ahead are fetched early. The answers are the same. On the Mental Omega mission SFATAL, where three soldiers repeat such a search every frame with about 5,000 refused steps each, path finding takes about 17% less time.
