---
key: KeepMoviesPlaying
scope: client-settings
label: Keep movies playing in the background
summary: Lets a movie go on playing while the game window is out of focus.
see_also: [KeepMoviesPlaying]
when_omitted:
  kind: value
  value: "no"
---

With `KeepMoviesPlaying=no`, the default, a movie pauses, with its sound, when the game window loses focus, and goes on when the window is back, as Yuri's Revenge does. With `yes` the movie plays on in the background, which suits a network game where the other players wait for the movie to end. The movie that a network game plays already ignores the window's focus.

The **Keep movies playing in the background** switch in the Movies group of the Debug tab of the settings sets the key. The tab shows only while [Debug mode](/keys/debugmode/) is on; a stored value still applies while it is hidden. A mod can force it on or off for every player with [`KeepMoviesPlaying`](/keys/keepmoviesplaying/#scope-global-rules) in `[AudioVisual]`, and that choice wins over this key. The setting changes only how a movie plays, never the game.

```ini title="RA2MD.INI"
[Options]
KeepMoviesPlaying=yes
```
