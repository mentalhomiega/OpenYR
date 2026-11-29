---
key: Summary
scope: campaign
label: Campaign story summary
summary: "A string table label for the story text the campaign list shows under the difficulty."
see_also: [Description, DebugOnly]
when_omitted:
  kind: value
  value: "none"
  note: The list shows no summary.
---

`Summary` is an Ares key of a campaign in `BATTLEMD.INI`. It names a string table label, and the text of the label is shown under the difficulty slider while the campaign is selected in the campaign list. A value no label matches is shown as written. When any listed campaign has a summary, the screen makes room for four lines of it, and a campaign without one leaves that space empty.

```ini title="BATTLEMD.INI"
[MYCAMP]
Scenario=MYCAMP01.MAP
Description=GUI:MyCampaign
Summary=GUI:MyCampaignSummary
```
