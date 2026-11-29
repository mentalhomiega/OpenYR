---
key: MultiMindControl.ReleaseVictim
scope: aircrafttype
summary: "With yes, a full controller with several slots lets go of its oldest units to take a new one."
see_also: [MindControl, MindControl.IgnoreSize, "system:mind-control"]
when_omitted:
  kind: value
  value: "the [General] value"
---

`MultiMindControl.ReleaseVictim` is a Phobos key for a mind controller with more than one control slot. A full controller normally cannot take another unit. With `yes`, it can, and it frees the units it took first, oldest first, until the new one fits. A controller with a single slot always works this way, and an [`InfiniteMindControl=yes`](/keys/infinitemindcontrol/) controller never runs out of slots.

When the type leaves the key out, the [`[General]` value](/keys/multimindcontrol.releasevictim/#scope-global-rules) applies.

```ini title="rulesmd.ini"
[MyMindMaster] ; example InfantryType
MultiMindControl.ReleaseVictim=yes
```
