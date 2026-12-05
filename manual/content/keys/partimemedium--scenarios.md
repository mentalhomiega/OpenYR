---
key: ParTimeMedium
scope: scenarios
label: Par time on normal
summary: "The par time for a mission won on normal difficulty, written hours:minutes:seconds."
see_also: [ParTimeEasy, ParTimeHard, CampaignScore.UnderParTheme, CampaignScore.OverParTheme]
when_omitted:
  kind: value
  value: "00:01:00"
---

```ini title="map file"
[Ranking]
ParTimeMedium=00:16:00
```

After a campaign mission won on normal difficulty, the score screen shows this time beside the player's time. When the player's time is no more than the par time, both counted in whole seconds, the screen shows the mission's under-par rank and message and plays [`CampaignScore.UnderParTheme`](/keys/campaignscore.underpartheme/); otherwise it shows the over-par ones and plays [`CampaignScore.OverParTheme`](/keys/campaignscore.overpartheme/). The rank texts are `UnderParTitle`, `UnderParMessage`, `OverParTitle` and `OverParMessage` in the same section.

A value that does not read as hours:minutes:seconds keeps the numbers it does read and counts the rest as zero, so `ParTimeMedium=15` is fifteen hours.
