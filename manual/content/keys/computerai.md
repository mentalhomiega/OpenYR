---
key: ComputerAI
label: Computer AI of a new match
summary: Sets the starting state of the Computer AI option in the lobbies.
see_also: [ComputerBaseDefenseResponse]
when_omitted:
  kind: value
  value: "Classic"
---

`ComputerAI` in `[MultiplayerDialogSettings]` sets the starting state of the Computer AI option in the skirmish lobby and the network rooms: `Classic` or `Improved`. A match started from a [launch file](/formats/spawn-ini/#the-options-every-house-plays-under) that does not name the option plays this value too. Any other word keeps the value read before it.

[The Computer AI option](/systems/ai-base-building/#the-computer-ai-option) describes what Improved changes. Campaign missions always play Classic.

```ini title="rulesmd.ini"
[MultiplayerDialogSettings]
ComputerAI=Improved
```
