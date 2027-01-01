---
key: Adjacent.Disallowed.Prohibit
summary: "Whether this structure cannot be placed near a structure of Adjacent.Disallowed at all."
see_also: [Adjacent.Disallowed]
when_omitted:
  kind: value
  value: "no"
---

`Adjacent.Disallowed.Prohibit` is a Phobos key. With `yes`, other structures beside the spot make no difference. The distance is `Adjacent`, or [`Adjacent.Disallowed.ProhibitDistance`](/keys/adjacent.disallowed.prohibitdistance/).

```ini title="rulesmd.ini"
[GAPILL]
Adjacent.Disallowed.Prohibit=yes
```
