---
type: action
id: TACTION_PLAY_INGAME_MOVIE_PAUSED
title: "Play Ingame Movie (pause game)..."
summary: "Plays a movie in the radar pane and freezes the game while it plays."
caveats:
  - "The movie is queued, announced and shown as [Play Ingame Movie...](/mapping/actions/taction-play-ingame-movie/) describes. The freeze begins with the movie's first frame, after EVA has announced it, and ends with its last."
  - "Only a campaign or skirmish game freezes. In a game against other players the movie plays while the game goes on."
  - "While the game is frozen no object moves, no trigger springs and the mission clock stops. The view stays drawn, input is ignored and the mouse pointer is hidden, as with Pause Game."
related:
  - type: action
    id: TACTION_PLAY_INGAME_MOVIE
  - type: action
    id: TACTION_PAUSE_GAME
---

```ini title="map file"
[Actions]
Briefing=1,117,0,2,0,0,0,0,A ; the third movie of the list plays while the game waits
```
