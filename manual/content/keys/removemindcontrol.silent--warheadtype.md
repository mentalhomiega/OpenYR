---
key: RemoveMindControl.Silent
scope: warheadtype
summary: "With yes, an object this warhead frees from mind control plays no release sound."
see_also: [RemoveMindControl, MindClearedSound, MindControl.Permanent.ReplaceSilent]
when_omitted:
  kind: value
  value: "the [AudioVisual] value"
---

`RemoveMindControl.Silent` is a Phobos key. With `yes`, no [`MindClearedSound`](/keys/mindclearedsound/) plays when this warhead lets an object go. It covers two cases:

- A [`RemoveMindControl=yes`](/keys/removemindcontrol/) hit frees an object from its controller.
- A [`MindControl.Permanent=yes`](/keys/mindcontrol.permanent/#scope-warheadtype) hit takes an object that a conventional controller holds, which frees it first.

When the warhead leaves the key out, the first case uses [`[AudioVisual]` `RemoveMindControl.Silent`](/keys/removemindcontrol.silent/#scope-global-rules) and the second [`MindControl.Permanent.ReplaceSilent`](/keys/mindcontrol.permanent.replacesilent/).
