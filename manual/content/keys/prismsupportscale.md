---
key: PrismSupportScale
summary: "The share of each supporter's modifier that a prism network under Ares rules adds to the shot."
see_also: ["PrismSupportModifier", "PrismForwarding.SupportModifier", "system:prism-towers"]
when_omitted:
  kind: value
  value: "50%"
---

Under [Ares rules](/systems/prism-towers/#prism-networks-under-ares-rules), each supporting tower adds its [`PrismForwarding.SupportModifier`](/keys/prismforwarding.supportmodifier/), or [`PrismSupportModifier`](/keys/prismsupportmodifier/) when that is unset, multiplied by this percent. With the default `PrismSupportModifier` of `125%` and this key at `50%`, each supporter adds 62.5% of the shot's damage. The stock network ignores this key. `100%` adds the full modifier.

```ini title="rulesmd.ini"
[General]
PrismSupportScale=100%
```
