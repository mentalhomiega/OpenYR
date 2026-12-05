---
key: DisplayIncome.Delay
scope: global-rules
label: Default for structure types
summary: "The frames over which a structure's income is added up into one text, for building types that do not set DisplayIncome.Delay."
see_also: [DisplayIncome.AllowAI]
when_omitted:
  kind: value
  value: "15"
---

`DisplayIncome.Delay` is a Phobos key. A structure that has `DisplayIncome` on adds up what it earns and shows one text every this many frames. A value below 1 counts as 1.

```ini title="rulesmd.ini"
[AudioVisual]
DisplayIncome=yes
DisplayIncome.Delay=15
```
`DisplayIncome` shows the credits a refinery gets from an ore unload, a slave miner from returned slaves and a grinder from what it grinds, and a loss to a spy as red text. Selling a unit at a repair bay shows its refund once `[AudioVisual]` `DisplayIncome` is on. `DisplayIncome.Houses` (default `all`) lists the players who see the text, judged from the structure's owner, and `DisplayIncome` and `.Houses` can be set on a building type as well.
