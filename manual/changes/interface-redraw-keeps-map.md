---
title: Keep the map picture when only the interface redraws
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A chat message, closing the chat line, the mission timer reaching zero and a change of who spies on a radar each asked for a redraw of the whole screen, which also redrew the whole terrain picture: about 115 ms at a 3840x2160 map view on a large Mental Omega mission. They now redraw the interface and leave the terrain picture as it is.
