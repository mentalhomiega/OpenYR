---
title: A full picture atlas no longer sends a map pass to software
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The GPU keeps the pictures of shapes and cached vehicles in an atlas of 8 MB. In the frame that filled it, the map pass copied every picture it drew, and on a view wider than 3840x2160, which Debug mode allows, that copy passed the limit of a pass, so the frame was drawn in software. The pass now copies only the pictures the atlas does not hold.
