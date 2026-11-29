---
key: HarvesterScanAfterUnload
scope: unittype
summary: "With yes, a harvester that has unloaded goes to the nearest ore if that is closer than the ore it last mined."
see_also: ["Harvester", "TiberiumLongScan"]
when_omitted:
  kind: value
  value: "the [General] value"
---

`HarvesterScanAfterUnload` is a Phobos key. A harvester that leaves the refinery after unloading normally heads back to the ore cell it last mined. With `yes`, it first searches for ore within [`TiberiumLongScan`](/keys/tiberiumlongscan/) of where it is, in the same way it looks for a new ore field, and heads to the ore found instead when that is nearer to it than the ore it last mined. A [`Weeder=yes`](/keys/weeder/) vehicle always goes back.

When the type leaves the key out, the [`[General]` value](/keys/harvesterscanafterunload/#scope-global-rules) applies.
