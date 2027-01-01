---
key: ExitThroughRoof
summary: "Whether the factory opens its roof, not its door, for the unit."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "`yes` with `JumpJet=yes` or `BalloonHover=yes`"
---

`ExitThroughRoof` is a Phobos key.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
ExitThroughRoof=no
```
