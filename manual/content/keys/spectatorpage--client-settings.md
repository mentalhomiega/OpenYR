---
key: SpectatorPage
scope: client-settings
label: Spectator page
see_also: [IsSpectator, HudScale]
when_omitted:
  kind: value
  value: "Basic"
  note: The table shows cash, power, kills, losses, score and orders a minute.
---

`SpectatorPage=` names the page of the table of players that a spectator, or a person who watches a replay, sees in the modern interface style: `None`, `Basic`, `Economy`, `Combat`, `Army`, `Production` or `Powers`. The key is read from the `[Options]` section of `RA2MD.INI`, and the picker above the table writes it when the spectator chooses a page. Any other value reads as `Basic`. The key does nothing for a person who plays.
