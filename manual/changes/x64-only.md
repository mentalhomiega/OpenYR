---
title: Build only for 64-bit Windows
category: internal
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

OpenTS now builds only for 64-bit Windows, and configuration stops for `-A Win32`. The 64-bit build runs faster, but it does not compute the same game as the 32-bit build, so a 32-bit build can no longer join a network game of the 64-bit build, and a replay plays only on the platform that recorded it. A save written by a 32-bit build still loads.
