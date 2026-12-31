---
key: KeepMoviesPlaying
scope: global-rules
label: Force movies to play on or pause out of focus from the rules
summary: Keeps movies playing, or pauses them, when the game window loses focus, for every player.
see_also: [KeepMoviesPlaying]
when_omitted:
  kind: value
  value: "auto, so the player decides"
---

`KeepMoviesPlaying=yes` in `[AudioVisual]` makes a movie play on for every player when the game window loses focus, `no` pauses it until the window is back, and any other value, such as `auto`, takes back a force that an earlier file set. It wins over [the player's setting](/keys/keepmoviesplaying/#scope-client-settings).

The game reads the key from the rules file and from a mod's rules overlay, in that order, and the last file that names it decides. The key is not kept in saved games, since a movie is not part of a game. A loaded game reads it from the same files again. It changes only how a movie plays, never the game.

```ini title="rulesmd.ini"
[AudioVisual]
KeepMoviesPlaying=yes
```
