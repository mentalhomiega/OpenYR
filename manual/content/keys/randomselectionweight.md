---
key: RandomSelectionWeight
summary: "This country's share of a random country pick."
see_also: [AIRandomSelectionWeight, Multiplay]
when_omitted:
  kind: value
  value: "1"
---

`RandomSelectionWeight` is an Ares key for a country with `Multiplay=yes`. When a player's country is left to chance, each such country is picked in proportion to its weight: one with 2 comes up twice as often as one with 1, and one with 0 never does. It weights the Random choice in the skirmish menu and in the CnCNet room, and a computer player's country unless the country sets [`AIRandomSelectionWeight`](/keys/airandomselectionweight/). A negative weight counts as 0; if every country is at 0, the pick ignores the weights.

```ini title="rulesmd.ini"
[Confederation] ; a country
RandomSelectionWeight=0
```
