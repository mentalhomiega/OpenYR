---
format_id: bink
title: Bink video
summary: Stores the full-motion video Yuri's Revenge ships, which the engine decodes itself and plays full screen or in the radar pane.
kind: binary
extensions:
  - .BIK
role: video
related:
  - { type: format, id: vqa }
  - { type: format, id: mix }
  - { type: system, id: movies-and-credits }
source_files:
  - code/binkmovie.cpp
  - code/movies.cpp
  - code/movie.cpp
  - code/bink/binkfile.cpp
  - code/bink/binkaudio.cpp
---

A `.BIK` file holds a Bink movie. Yuri's Revenge ships its movies in this format inside its movie archives, such as `MOVMD03.MIX`. OpenYR decodes Bink 1 movies, revisions `b` and `f` to `k`, with its own decoder, which is based on FFmpeg's. It does not use `BINKW32.DLL`, so every build plays them, the 64-bit build included.

The pictures of the Yuri's Revenge and Red Alert 2 movies are the same, pixel for pixel, as those the `BINKW32.DLL` of Yuri's Revenge produces. Their sound differs from that library's by one step of the 16-bit sample in one sample in 500 to 1,200, and is otherwise the same.

A Bink 2 movie, or a file that is not a Bink movie, does not play, and the game goes on.

## Which movies play as Bink

A request to play a movie named with `.BIK` plays that file. A request for a `.VQA` file that does not exist plays the `.BIK` file of the same name when that exists, so a scenario's [`Intro`](/keys/intro/) or `Win` movie can be shipped as either format. A `.VQA` file that exists always plays as a [VQA movie](/formats/vqa/).

Full-screen movies and movies in the radar pane play as Bink. The graphical menus play VQA movies only.

## Playback

The game reads the whole movie file into memory, then draws it a frame at a time at the movie's own size, centered on the screen. A movie larger than the screen is cropped to its middle: an 800 by 600 movie on a 640 by 480 screen loses 80 pixels at each side and 60 at the top and bottom. [`StretchMovies`](/keys/stretchmovies/) scales the whole movie to fit instead, as it does for a VQA movie.

- Escape ends the movie. In a game against other machines, the votes described in [Multiplayer movies](/systems/multiplayer-movies/) decide.
- The movie pauses while the game window is in the background and continues when it returns, unless [`KeepMoviesPlaying`](/keys/keepmoviesplaying/) is on.
- The sound plays through the engine's mixer at the engine's master volume times the [movies volume](/keys/movievolume/), and a change to the movies volume applies at once. The music and sound effect volume settings do not change it. A movie with several sound tracks plays the first.
- The picture keeps time with the sound, or with the clock for a movie without sound. A frame that is already late when the next one is due is decoded but not shown.

## In the radar pane

A movie that a trigger's [Play Ingame Movie...](/mapping/actions/taction-play-ingame-movie/) action starts plays in the radar pane while the mission goes on. The radar movies of Yuri's Revenge and Red Alert 2 are 140 by 110 pixels.

- The classic interface draws the movie at its own size, one pixel above and three to the left of the radar map's corner, where Yuri's Revenge draws it. The modern interface scales it to the largest size that fits its radar box and keeps its shape.
- The movie pauses while a menu holds the mission or the game window is in the background. [`KeepMoviesPlaying`](/keys/keepmoviesplaying/) does not change this.
- A movie that falls behind its sound, because the game drew no picture for a while, shows the newest frame that is due.
