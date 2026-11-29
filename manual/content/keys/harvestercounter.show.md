---
key: HarvesterCounter.Show
summary: "With yes, the sidebar shows how many of the player's harvesters are at work out of all of them."
see_also: ["system:sidebar", "system:power", "HarvesterCounter.Label", "HarvesterCounter.ConditionYellow", "HarvesterCounter.ConditionRed"]
when_omitted:
  kind: value
  value: "no"
---

HarvesterCounter.Show is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. The counter reads `active/total`. A vehicle counts when its type has [`Harvester=yes`](/keys/harvester/) or [`Enslaves=`](/keys/enslaves/), and it is at work while its mission is harvest, return to the refinery, unload, move or enter. [The power and harvester counters](/systems/sidebar/#the-power-and-harvester-counters) gives the colours and where it is drawn.

```ini title="UIMD.INI"
[Sidebar]
HarvesterCounter.Show=yes
```
