---
key: KeepMoviesPlaying
scope: global-rules
label: Force movies to play on or pause out of focus from the rules
summary: Keeps movies playing, or pauses them, when the game window loses focus, for every player.
when_omitted:
  kind: value
  value: "no, so a movie pauses out of focus"
---

`KeepMoviesPlaying=yes` in `[AudioVisual]` makes a movie play on for every player when the game window loses focus. Left unset, or set to `no`, a movie pauses until the window is back, as Yuri's Revenge does, and any other value, such as `auto`, takes back a force that an earlier file set.

The game reads the key from the rules file and from a mod's rules overlay, in that order, and the last file that names it decides. The key is not kept in saved games, since a movie is not part of a game, and every mission reads the rules again. It changes only how a movie plays, never the game. A movie that a network game plays ignores the window's focus whatever the key says.

```ini title="rulesmd.ini"
[AudioVisual]
KeepMoviesPlaying=yes
```
