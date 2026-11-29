---
key: ShowDebugCampaigns
summary: Also lists the campaigns marked DebugOnly in the campaign list.
see_also: [DebugOnly, ShowSummary]
when_omitted:
  kind: value
  value: "no"
---

`ShowDebugCampaigns` is an Ares key of `[UISettings]` in the UI file. With `yes`, the campaign list offers a campaign marked [`DebugOnly=yes`](/keys/debugonly/) beside the others, in the order of `[Battles]`. Without it the list leaves those campaigns out. A campaign the game cannot start, such as one whose `RequiredAddon` matches no installed expansion, stays out either way.

```ini title="UIMD.INI"
[UISettings]
ShowDebugCampaigns=yes
```
