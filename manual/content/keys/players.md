---
key: Players
summary: Parsed player limit that the engine never uses.
no_effect: true
when_omitted:
  kind: value
  value: "8"
---

The multiplayer player limits are fixed in the engine, whatever this key holds: a match seats up to 16 houses, a LAN game up to 16 people, the rooms of the built-in CnCNet lobby up to 16, and the rooms of the CnCNet client 8. The engine never updates a limit from this key.

In a network game, `F1` to `F8` open the in-game message line, whatever the number of players. `F8` addresses everyone, and `F1` to `F7` address the other players in connection order. [The multiplayer message keys](/commands/fixed-multiplayer-message/) cover when each key responds.
