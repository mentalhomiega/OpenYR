---
key: ExcludeFromMultipleFactoryBonus
summary: "Whether this factory is left out of the production bonus for several factories."
see_also: [MultipleFactory]
when_omitted:
  kind: value
  value: "no"
---

`ExcludeFromMultipleFactoryBonus` is a Phobos key. The factory still builds. `MultipleFactory` counts only the other factories of its kind.

```ini title="rulesmd.ini"
[GAWEAP]
ExcludeFromMultipleFactoryBonus=yes
```
