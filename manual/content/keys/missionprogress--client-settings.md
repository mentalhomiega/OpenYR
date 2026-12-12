---
key: MissionProgress
scope: client-settings
label: Mission progress
summary: Shows how many missions of each group the player has won in the mission list.
see_also: [MissionProgress]
when_omitted:
  kind: value
  value: "yes"
---

With `MissionProgress=yes`, the default, each group header of the mission list counts the missions won, such as `Yuri's Revenge: Allied (5 / 12 completed)`. With `MissionProgress=no` the header shows only the number of missions in the group.

A campaign mission counts as won once the player wins the map the mission starts with, in a solo game that is not a replay. The won maps are kept per player in `MissionProgress.ini` in the user folder, by map file name. Missions won before this record existed are not counted.

The **Mission progress** switch on the Graphics settings page sets the key. A mod can force it for every player with `Progress` in `[Missions]` of its `mod.ini`.

```ini title="RA2MD.INI"
[Options]
MissionProgress=no
```
