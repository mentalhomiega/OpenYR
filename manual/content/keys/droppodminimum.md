---
key: DropPodMinimum
summary: "The Ares name of DropPodInfantryMinimum, the smallest squad the Drop Pods superweapon drops."
see_also: [DropPodInfantryMinimum, DropPodMaximum, "system:drop-pods"]
when_omitted:
  kind: computed
  note: "`DropPodInfantryMinimum`, which starts at 3."
---

`DropPodMinimum` in `[General]` sets the same number as [`DropPodInfantryMinimum`](/keys/droppodinfantryminimum/), and wins when the rules write both. A superweapon's own [`DropPod.Minimum`](/keys/droppod.minimum/) overrides either. The Ares documentation gives the key a default of 0; we keep the Tiberian Sun default of 3, so rules that set neither name drop as before.

```ini title="rulesmd.ini"
[General]
DropPodMinimum=5
```
