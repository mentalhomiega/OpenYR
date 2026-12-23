---
title: Transmissions play in the radar again
category: fix
release: 0.2.0
targets:
- type: action
  id: TACTION_PLAY_INGAME_MOVIE
  effect: changed
- type: action
  id: TACTION_PLAY_INGAME_MOVIE_PAUSED
  effect: changed
- type: format
  id: bink
  effect: changed
credit: [MentalHomiega]
---

The movies in which an officer speaks to the player from the radar now play in the Yuri's Revenge and Red Alert 2 missions. The games ship them as Bink files, and the radar played only VQA files, so nothing was seen or heard. [Play Ingame Movie (pause game)](/mapping/actions/taction-play-ingame-movie-paused/) now holds a campaign or skirmish game still while its movie plays, as Yuri's Revenge does.

Leaving or loading a mission during a transmission no longer leaves the sound at half volume.
