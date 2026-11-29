---
key: Cloakable.Powered
summary: "With yes, a structure of this type cloaks itself only while it has power."
see_also: [Cloakable, Powered, "Cloakable.Deployed"]
when_omitted:
  kind: value
  value: "no"
---

With `Cloakable.Powered=yes`, a structure whose type is [`Cloakable=yes`](/keys/cloakable/), or that has the CLOAK ability, drops its cloak whenever it is out of service, and cloaks again when it is back. It is out of service while it is switched off or its owner is short of power, unless two soldiers overpower it; while an EMP disables it; while it is being built or sold; and, for a [`NeedsEngineer=yes`](/keys/needsengineer/) structure, until an engineer captures it. A structure that draws no power is never short of power. With the default `no` a cloakable structure stays cloaked without power. A cloak generator still cloaks it either way. An Ares key.

```ini title="rulesmd.ini"
[MYTOWER] ; a BuildingType
Cloakable=yes
Cloakable.Powered=yes
```
