---
key: ShowSummary
summary: Whether the campaign list shows a campaign's summary under the difficulty.
see_also: [Summary, ShowDebugCampaigns]
when_omitted:
  kind: value
  value: "yes"
---

`ShowSummary` is an Ares key of `[UISettings]` in the UI file. With `no`, the campaign list never shows a [`Summary`](/keys/summary/#scope-campaign) and keeps the room it would take; with the default `yes`, the list shows the selected campaign's summary when any listed campaign has one.

```ini title="UIMD.INI"
[UISettings]
ShowSummary=no
```
