---
key: MindControl.Permanent.ReplaceSilent
summary: "With yes, a permanent capture that takes an object from a conventional controller plays no release sound."
see_also: [MindControl.Permanent, RemoveMindControl.Silent, MindClearedSound]
when_omitted:
  kind: value
  value: "no"
---

This Phobos key applies when a [`MindControl.Permanent=yes`](/keys/mindcontrol.permanent/#scope-warheadtype) warhead takes an object that a controller such as Yuri holds. The controller lets the object go first, which normally plays [`MindClearedSound`](/keys/mindclearedsound/). With `yes`, that sound is skipped. A warhead's own [`RemoveMindControl.Silent`](/keys/removemindcontrol.silent/#scope-warheadtype) overrides this value.

```ini title="rulesmd.ini"
[AudioVisual]
MindControl.Permanent.ReplaceSilent=yes
```
