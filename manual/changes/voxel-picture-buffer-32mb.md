---
title: Large vehicle battles render fewer vehicle pictures
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The store of rendered vehicle pictures grew from 8 MB to 32 MB. In a large battle at a wide view the smaller store filled every 800 frames and every picture in it was rendered again.
