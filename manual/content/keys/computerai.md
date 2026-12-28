---
key: ComputerAI
label: Computer AI of a new match
summary: Sets the AI of the first computer player added in a lobby.
see_also: [ComputerBaseDefenseResponse]
when_omitted:
  kind: value
  value: "Classic"
---

`ComputerAI` in `[MultiplayerDialogSettings]` sets the AI of the first computer player added in the skirmish lobby or a network room: `Classic` or `Improved`. Each one added later takes the AI of the last. A match started from a [launch file](/formats/spawn-ini/#the-options-every-house-plays-under) that does not name one plays this value too. Any other word keeps the value read before it.

[The Computer AI option](/systems/ai-base-building/#the-computer-ai-option) describes what Improved changes. Campaign missions always play Classic.

```ini title="rulesmd.ini"
[MultiplayerDialogSettings]
ComputerAI=Improved
```
