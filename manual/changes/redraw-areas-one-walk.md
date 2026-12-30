---
title: Redrawn ground reads the objects of the map once
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

Each picture that redrew a part of the ground walked every ground object of the map twice, once for the trees and once for the structures. One walk now finds both, which helps most on missions with thousands of structures and trees.
