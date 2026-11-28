---
key: PrismForwarding.Intensity
summary: "How much thicker the beams of this firing prism tower's network get, under Ares rules."
see_also: [PrismForwarding, PrismType, "system:prism-towers"]
when_omitted:
  kind: value
  value: "-2"
---

`PrismForwarding.Intensity` is read from the firing tower and sets the thickness of every beam in its network. A negative value is added to the firing beam's 3 pixels while any tower supports it, so the default `-2` gives the stock 5 pixels, and support beams keep their thickness. A positive value adds that many pixels to each beam for every link behind the tower that draws it, support beams included; `0` thickens nothing. See [Prism networks under Ares rules](/systems/prism-towers/#prism-networks-under-ares-rules). An Ares key.

```ini title="rulesmd.ini"
[ATESLA]
PrismForwarding.MaxChainLength=3
PrismForwarding.Intensity=1
```
