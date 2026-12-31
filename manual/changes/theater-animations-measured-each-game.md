---
title: Measure theater animations in every game
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

An animation with NewTheater=yes and LoopEnd=0 in the art file took its loop end from its image only in the first game played on a theater. In later games on the same theater it had none, which could also put two machines of a network match out of sync. No animation of Yuri's Revenge that plays in a game is affected.
