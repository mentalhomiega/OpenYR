---
title: End a freeze from path search threads that start late
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

With `ParallelPaths=yes`, the first paths of a match no longer wait for new threads to start. On a busy computer, or while Windows loads a file for the graphics driver, a thread can start late, and the game stood still until it did. The game now searches with the threads that are there.
