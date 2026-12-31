---
title: End freezes from threads that start late
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A redraw of the whole view and a save the game makes by itself no longer wait for new threads to start. On a busy computer, or while Windows loads a file for the graphics driver, a thread can start late, and the game stood still until it did. The same holds for the first paths of a match with `ParallelPaths=yes`. The threads now start once and are kept.
