---
title: The whole view is redrawn faster
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

Drawing the whole view again, as after a change of the map's light, a jump of the camera or a reveal of the map, holds the game up for about half as long. The ground is drawn by up to four threads and eight pixels at a time. The picture is the same.
