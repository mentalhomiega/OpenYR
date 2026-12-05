---
key: CampaignListSize
summary: The number of campaigns the campaign list shows without scrolling.
see_also: [ShowSummary, ShowDebugCampaigns]
when_omitted:
  kind: computed
  note: The list keeps its own height, which shows about six campaigns.
---

`CampaignListSize` is an Ares key of `[UISettings]` in the UI file. It sets how many campaigns the list shows before it scrolls, and the dialog grows or shrinks with it. A value below 3 counts as 3. The most it allows is 14 campaigns, or 18 with [`ShowSummary=no`](/keys/showsummary/). Ares counts 7 when the key is missing; the list here keeps its own height unless the file sets the key.

```ini title="UIMD.INI"
[UISettings]
CampaignListSize=10
```
