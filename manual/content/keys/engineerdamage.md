---
key: EngineerDamage
summary: The fraction of maximum strength an enemy structure loses to an engineer who cannot capture it yet.
see_also: ["system:capture", EngineerCaptureLevel]
when_omitted:
  kind: value
  value: "0"
---

An engineer that enters a non-allied structure above [`EngineerCaptureLevel`](/keys/engineercapturelevel/) takes this fraction of the structure's maximum strength off it, whatever strength it has left. At `0` the structure loses nothing, and the engineer is used up all the same. Like the level, the value applies outside a campaign while the Multi Engineer option is on.

A value above `EngineerCaptureLevel` can destroy a structure that is just above the level. The engineer counts as its destroyer.

The damage uses [`C4Warhead`](/keys/c4warhead/) and ignores armor and [`Immune=yes`](/keys/immune/), as [Damaging it instead](/systems/capture/#damaging-it-instead) explains. While both this key and `EngineerCaptureLevel` have their default values, the Multi Engineer option uses [`ConditionRed`](/keys/conditionred/) in their place.
