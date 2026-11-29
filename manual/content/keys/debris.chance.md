---
key: Debris.Chance
summary: "The percent chance that a chain reaction in a cell of this tiberium leaves debris."
see_also: [Debris, TiberiumChainReaction, "system:tiberium"]
when_omitted:
  kind: value
  value: "33"
---

`Debris.Chance` is an Ares key for a tiberium type. When an animation with [`TiberiumChainReaction=yes`](/keys/tiberiumchainreaction/) clears a cell of this tiberium, one of its [`Debris`](/keys/debris/) animations is left behind at this chance, in percent. `0` leaves none and `100` always leaves one. A type with no `Debris` leaves nothing at any chance.

At the default of `33` the game keeps the stock one-in-three test; any other figure is rolled with the game's random numbers.

```ini title="rulesmd.ini"
[Cruentus] ; a Tiberium type
Debris.Chance=100
```
