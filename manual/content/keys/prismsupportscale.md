---
key: PrismSupportScale
summary: "The share of each supporter's modifier that a prism network under Ares rules adds to the shot."
see_also: ["PrismSupportModifier", "PrismForwarding.SupportModifier", "system:prism-towers"]
when_omitted:
  kind: value
  value: "100%"
---

Under [Ares rules](/systems/prism-towers/#prism-networks-under-ares-rules), each supporting tower adds its [`PrismForwarding.SupportModifier`](/keys/prismforwarding.supportmodifier/), or [`PrismSupportModifier`](/keys/prismsupportmodifier/) when that is unset, multiplied by this percent. At the default `100%`, each supporter adds the full modifier, as the Ares documentation says and the real game does: with the default `PrismSupportModifier` of `125%`, each supporter adds 125% of the shot's damage. A lower value weakens prism networks; at `50%`, each supporter adds 62.5%. The stock network ignores this key.

```ini title="rulesmd.ini"
[General]
PrismSupportScale=50%
```
