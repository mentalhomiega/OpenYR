---
key: EvenPacing
scope: client-settings
label: Even pacing
when_omitted:
  kind: value
  value: "no"
---

`EvenPacing=yes` makes a network match smoother when the players' PCs do not run at exactly the same speed. While your PC runs ahead of another player's, each of your game frames lasts 1 to 4 ms longer.

Without it, the faster PC runs ahead until it has to wait for the other player on most turns. Each hitch or lost packet on the other side then stops it for about the full length of the hitch. With it, your PC keeps a reserve that takes up short hitches. A hitch longer than the reserve still causes a wait.

The slowest player's PC sets the speed of the match with or without the setting. The setting has no effect until the game has measured the connection to the other players, and none in a match without other players.

Players with and without it can play together. It helps the player who has it on and is ahead, so turn it on for every player. The game reads the setting at startup, and the options screens leave it as the file has it.

```ini title="RA2MD.INI"
[Options]
EvenPacing=yes
```
