---
key: DecloakDamagedTargets
scope: global-rules
summary: "Whether hits uncloak the objects they damage, for warheads that do not say."
see_also: [Cloakable]
when_omitted:
  kind: value
  value: "yes"
---

This Phobos key is the value [`DecloakDamagedTargets`](/keys/decloakdamagedtargets/#scope-warheadtype) takes on a warhead that does not set it. With `no`, hits leave cloaked objects cloaked unless their warhead sets `DecloakDamagedTargets=yes`.

```ini title="rulesmd.ini"
[General]
DecloakDamagedTargets=no
```
