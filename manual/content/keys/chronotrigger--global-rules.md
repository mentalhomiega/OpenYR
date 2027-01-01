---
key: ChronoTrigger
scope: global-rules
summary: Whether a teleporting object's hold after landing grows with the distance it teleports.
see_also: ["system:tiberium", "Teleporter", "ChronoDistanceFactor", "ChronoMinimumDelay", "ChronoDelay"]
when_omitted:
  kind: value
  value: "yes"
---

```ini title="rules.ini"
[General]
ChronoTrigger=yes
```

With `yes`, a teleporting object holds for its distance divided by [`ChronoDistanceFactor`](/keys/chronodistancefactor/) after it lands, and never less than [`ChronoMinimumDelay`](/keys/chronominimumdelay/). With `no`, every landing holds only `ChronoMinimumDelay`. Under [`ChronoRangeMinimum`](/keys/chronorangeminimum/) the hold is always `ChronoMinimumDelay`.
