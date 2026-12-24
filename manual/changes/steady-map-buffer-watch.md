---
title: Structures that pulse under the Iron Curtain cost less to draw
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A structure under the Iron Curtain pulses, so the ground, depth and light values around it are drawn again in every frame. Each of those frames paid a memory page fault for every page of the area, because the watch that tells the GPU map pass what was written was reset each time. An area that is written in 16 passes in a row now keeps its pages unwatched until a pass has sent them whole. The picture is the same.
