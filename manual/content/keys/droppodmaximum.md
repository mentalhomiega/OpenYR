---
key: DropPodMaximum
summary: "The Ares name of DropPodInfantryMaximum, the largest squad the Drop Pods superweapon drops."
see_also: [DropPodInfantryMaximum, DropPodMinimum, "system:drop-pods"]
when_omitted:
  kind: computed
  note: "`DropPodInfantryMaximum`, which starts at 5."
---

`DropPodMaximum` in `[General]` sets the same number as [`DropPodInfantryMaximum`](/keys/droppodinfantrymaximum/), and wins when the rules write both. A superweapon's own [`DropPod.Maximum`](/keys/droppod.maximum/) overrides either. The Ares documentation gives the key a default of 0; we keep the Tiberian Sun default of 5, so rules that set neither name drop as before.

```ini title="rulesmd.ini"
[General]
DropPodMaximum=8
```
